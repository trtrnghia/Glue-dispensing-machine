# Call Graph & Architectural Execution Paths — GLUE01

> **Document Status:** Complete & Cross-Verified  
> **Key References:** `GlueApplyDesktop/`, `testhalcon/test.py`, `Marlin-2.1.2.5/GcodeExecute.cpp`

---

## 1. Primary Execution Call Graphs

### 1.1 Offline Mode: CAD Ingestion to Job Package Export

```mermaid
flowchart TD
    User([User Action / CLI]) --> LoadStep["MainWindow::load_step_file(path)"]
    
    subgraph CAD_Loading ["CAD Loading & Preprocessing"]
        LoadStep --> StepLoad["StepReader::load_file(path)"]
        StepLoad --> ReadFile["STEPControl_Reader::ReadFile()"]
        ReadFile --> Transfer["STEPControl_Reader::TransferRoots()"]
        Transfer --> Rebuild["StepReader::rebuild()"]
        Rebuild --> Extract["StepReader::extract_entities()"]
        Extract --> BndLib["BRepBndLib::Add() -> compute_bounding_box()"]
        Rebuild --> Centroid["StepReader::compute_body_center()"]
        Centroid --> VolProps["BRepGProp::VolumeProperties()"]
    end

    subgraph User_Transformation ["Optional Body Rotation"]
        User --> Rotate["StepReader::rotate_around_body_center(ax, ay, az)"]
        Rotate --> Trsf["gp_Trsf::SetRotation()"]
        Trsf --> BRepTrsf["BRepBuilderAPI_Transform::Shape()"]
        BRepTrsf --> Rebuild
    end

    subgraph Feature_Extraction ["Toolpath & Working Face Extraction"]
        User --> PickFace["FacePicker::extract_working_face(face)"]
        PickFace --> IsPlanar["FacePicker::is_planar()"]
        PickFace --> LocalAxes["FacePicker::compute_local_axes()"]
        
        LocalAxes --> FilterEdges["SpatialFilter::filter_edges()"]
        FilterEdges --> DistCheck["WorkingFace::distance_to_plane()"]
        
        FilterEdges --> ExtractPaths["DispenseGeometryExtractor::extract_paths()"]
        ExtractPaths --> ChainSegs["DispenseGeometryExtractor::chain_segments()"]
    end

    subgraph Vision_Training ["HLR & Template Pyramid Training"]
        PickFace --> ProjectHLR["HlrProjector::project()"]
        ProjectHLR --> HLRAlgo["HLRBRep_Algo::Update() & PolyData()"]
        
        ProjectHLR --> GenRaster["RasterGenerator::generate_raster()"]
        GenRaster --> DrawAA["cv::line(..., cv::LINE_AA)"]
        DrawAA --> Blur["cv::GaussianBlur(sigma=0.8)"]
        
        GenRaster --> TrainTpl["TemplateTrainer::train()"]
        TrainTpl --> PyrDown["cv::pyrDown() [Levels 0, 1, 2]"]
        PyrDown --> SobelUnit["Sobel Gx, Gy -> Magnitude M -> (Gx/M, Gy/M)"]
    end

    subgraph Export ["Job Package Export"]
        ExtractPaths --> ExportPkg["JobPackage::export_package(dir)"]
        TrainTpl --> ExportPkg
        ExportPkg --> JsonWrite["JobConfig::to_json() -> job_config.json"]
        ExportPkg --> DxfWrite["DxfExporter::export_dxf_mm() -> template.dxf"]
        ExportPkg --> ImgWrite["cv::imwrite() -> template_model.png, preview.png"]
    end
```

---

### 1.2 Online Mode: Camera Frame to Robot Motion Dispatch

```mermaid
flowchart TD
    Cam([Camera Frame / Simulator]) --> MatchRun["ShapeMatcher::match(target_image, tpl)"]
    
    subgraph Preprocessing ["Target Image Gradient Normalization"]
        MatchRun --> Preproc["ShapeMatcher::preprocess()"]
        Preproc --> Gray["cv::cvtColor(CV_BGR2GRAY)"]
        Gray --> SobelTgt["cv::Sobel(gx, gy) -> cv::magnitude()"]
        SobelTgt --> NormTgt["nx = gx/mag, ny = gy/mag"]
    end

    subgraph Hierarchical_Search ["Coarse-to-Fine Search"]
        NormTgt --> CoarseSearch["Level 2 Coarse Search (Step 3 deg, [0, 360))"]
        CoarseSearch --> EvalPose["ShapeMatcher::evaluate_pose()"]
        EvalPose --> DotProd["Dot Product sum(target_n . tpl_n) / count"]
        
        DotProd --> TopCands["Filter Candidates (Score >= 0.50)"]
        TopCands --> FineSearch["Level 0 Fine Search (+/- 3 deg, Step 0.5 deg)"]
        FineSearch --> Subpixel["Parabolic Quadratic Peak Interpolation"]
    end

    subgraph Safety_Gate ["Interlock & Tilt Rejection"]
        Subpixel --> Gate["TiltRejector::evaluate(match_result)"]
        Gate --> Classify["TiltRejector::classify()"]
        Classify --> CheckScore{"Score >= 0.82?"}
        Classify --> CheckBounds{"In Frame Bounds?"}
        
        CheckScore -- No --> Halt["Throw MatchRejectedError (HALT DISPATCH)"]
        CheckBounds -- No --> Halt
    end

    subgraph Motion_Synthesis ["Coordinate Mapping & G-Code Generation"]
        CheckScore -- Yes --> MapPath["CoordinateMapper::transform_path_to_robot()"]
        MapPath --> HTransform["CoordinateTransform::cad_local_to_robot_mm()"]
        HTransform --> Homography["RobotPoint = H_cam_robot * CamPixel"]
        
        Homography --> GenGcode["GcodeGenerator::generate_gcode()"]
        GenGcode --> SafeCheck["GcodeGenerator::validate_safety()"]
        SafeCheck --> EmitComp["GcodeGenerator::emit_path_with_valve_compensation()"]
        EmitComp --> SplitL["Calculate Shutoff Point: L_total - Delta_L"]
        SplitL --> GcodeOut["Emit G1 -> M9 (Early OFF) -> G1 -> G0 Z_safe"]
    end

    subgraph Controller_Stream ["Hardware Execution"]
        GcodeOut --> SerialSend["GcodeExecutor::streamFile() / sendRawCommand()"]
        SerialSend --> WriteUART["Win32Serial::writeString() -> COM Port"]
        WriteUART --> MCU["Marlin 2.1.2.5 MCU (ATmega2560)"]
    end
```

---

### 1.3 Conveyor Real-Time Tracking Loop (`testhalcon/test.py`)

```
test.py Main Loop:
├── cv2.VideoCapture::read() -> BGR Frame
├── HalconEngineSim::find_scaled_shape_model()
│   ├── cv2.pyrDown(cv2.pyrDown(gray)) -> Level 2 Image
│   ├── cv2.Sobel(gx, gy) -> Normalized Gradients (nx, ny)
│   ├── Point List Lookup Table Slicing (Vectorized dot product)
│   ├── Non-Maximum Suppression (Distance gate > 0.8 * R)
│   └── Full-Res ROI Fine Point List Lookup -> Subpixel Pose (row, col, angle, scale, score)
│
├── GlueDispenserSimulation::update_tracker(col, row, scale, angle)
│   ├── Predict next workpiece position: pred_x = cx - 4.2 px
│   ├── Associative distance gate: hypot(det_x - pred_x, det_y - cy) < 45 px
│   ├── Match association: update cx, cy, scale, angle, reset misses = 0, is_visible = True
│   ├── Miss handling: misses += 1, is_visible = False
│   ├── Add newly visible workpieces (50 < col < 1870)
│   └── Purge dead workpieces: (cx < 40 px OR misses >= 3)
│
├── GlueDispenserSimulation::step_nozzle()
│   ├── Check active workpiece validity (abort if cx < 200 or misses >= 3)
│   ├── State == IDLE:
│   │   └── Search pending workpieces with cx > 350; sort by cx DESCENDING (Right-to-Left priority)
│   ├── State == TRAVELING:
│   │   └── Step toward path start: dx = (target_u - x)/d * step_px (G0 @ 1000 mm/s)
│   ├── State == DISPENSING:
│   │   ├── Advance progress += 2.92 pts/frame (G1 @ 373 mm/s)
│   │   ├── Rigid Geometric Anchor: u, v = cx + s*R(theta)*p_cad
│   │   └── If progress >= 70: mark COMPLETED, completed_count += 1, state = IDLE
│
└── GlueDispenserSimulation::render_hud(canvas)
    ├── Top-Left System Status Card (State, speed, coords, yield, progress bar, FPS)
    ├── Top-Right Legend Card (Center cross, dispensed green line, nozzle dot)
    └── Draw active nozzle marker & continuous green polyline
```

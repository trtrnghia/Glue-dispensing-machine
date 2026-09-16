"""
pathplanning.py
Module for XY-axis path planning by regressing edges on an image.

Pipeline:
  1. Read image from file (read_image).
  2. Detect initial edge using Canny edge detection (detect_edges_canny).
  3. Calibrate camera / compute height from camera to object (CameraCalibrator, get_height_from_camera).
  4. Dilate edge mask based on object height so the resulting edge width is 4.0 mm (dilate_edge_to_physical_width).
  5. Run Canny edge detection again on the dilated mask to extract two distinct lines (detect_two_lines_canny).
  6. Regress the two lines using parametric polynomial curves (x(t), y(t)) to produce smooth XY coordinates.
  7. Convert pixel paths to physical XY machine coordinates (mm) and generate G-code.
"""

from __future__ import annotations

import os
import math
import argparse
from typing import List, Tuple, Optional, Dict, Any

import cv2 # type: ignore
import numpy as np # type: ignore


# =====================================================================
# 1. Image I/O
# =====================================================================

def read_image(image_path: str, to_gray: bool = False) -> np.ndarray:
    """
    Read an image from disk.

    Args:
        image_path: Path to the image file.
        to_gray: If True, returns a single-channel grayscale image.
                 If False, returns a 3-channel BGR image.

    Returns:
        np.ndarray: Loaded image array.

    Raises:
        FileNotFoundError: If the file does not exist.
        ValueError: If the file cannot be decoded as an image.
    """
    if not os.path.exists(image_path):
        raise FileNotFoundError(f"Image not found at path: {image_path}")

    # Use cv2.imdecode with np.fromfile to support Unicode file paths on Windows
    raw_data = np.fromfile(image_path, dtype=np.uint8)
    flag = cv2.IMREAD_GRAYSCALE if to_gray else cv2.IMREAD_COLOR
    img = cv2.imdecode(raw_data, flag)

    if img is None:
        raise ValueError(f"Failed to decode image file: {image_path}")

    return img


# =====================================================================
# 2. Canny Edge Detection (Stage 1)
# =====================================================================

def detect_edges_canny(
    image: np.ndarray,
    low_threshold: int = 50,
    high_threshold: int = 150,
    blur_ksize: int = 5,
    aperture_size: int = 3,
    l2_gradient: bool = True
) -> np.ndarray:
    """
    Apply Gaussian blur followed by Canny edge detection to extract edges.

    Args:
        image: Input image (BGR or grayscale).
        low_threshold: Lower threshold for hysteresis in Canny.
        high_threshold: Upper threshold for hysteresis in Canny.
        blur_ksize: Kernel size for Gaussian blur (must be odd, e.g. 3, 5, 7).
        aperture_size: Sobel aperture size for Canny (default 3).
        l2_gradient: If True, uses more accurate L2 norm for gradient magnitude.

    Returns:
        np.ndarray: Binary edge map (uint8, values 0 or 255).
    """
    if image.ndim == 3:
        gray = cv2.cvtColor(image, cv2.COLOR_BGR2GRAY)
    else:
        gray = image.copy()

    if blur_ksize > 1:
        if blur_ksize % 2 == 0:
            blur_ksize += 1
        blurred = cv2.GaussianBlur(gray, (blur_ksize, blur_ksize), 0)
    else:
        blurred = gray

    edges = cv2.Canny(
        blurred,
        threshold1=low_threshold,
        threshold2=high_threshold,
        apertureSize=aperture_size,
        L2gradient=l2_gradient
    )
    return edges


# =====================================================================
# 3. Camera Calibration & Height Estimation
# =====================================================================

class CameraCalibrator:
    """
    Handles camera calibration, distance/height estimation, and pixel-to-mm conversions.
    """

    def __init__(
        self,
        focal_length_px: float = 800.0,
        optical_center: Optional[Tuple[float, float]] = None,
        dist_coeffs: Optional[np.ndarray] = None
    ):
        """
        Args:
            focal_length_px: Camera focal length in pixels (fx ~ fy).
            optical_center: (cx, cy) principal point. If None, defaults to image center upon request.
            dist_coeffs: Optional lens distortion coefficients [k1, k2, p1, p2, k3].
        """
        self.focal_length_px = float(focal_length_px)
        self.optical_center = optical_center
        self.dist_coeffs = dist_coeffs

    @classmethod
    def from_reference(
        cls,
        ref_height_mm: float,
        ref_object_size_mm: float,
        ref_object_size_px: float,
        optical_center: Optional[Tuple[float, float]] = None
    ) -> CameraCalibrator:
        """
        Calibrate focal length from a known reference object:
            focal_length_px = (ref_object_size_px * ref_height_mm) / ref_object_size_mm

        Args:
            ref_height_mm: Known reference distance from camera to object (mm).
            ref_object_size_mm: Known physical size of the reference object (mm).
            ref_object_size_px: Measured pixel size of reference object at ref_height_mm.
            optical_center: Optional (cx, cy) optical center.
        """
        if ref_object_size_mm <= 0:
            raise ValueError("ref_object_size_mm must be positive")
        focal_length_px = (ref_object_size_px * ref_height_mm) / ref_object_size_mm
        return cls(focal_length_px=focal_length_px, optical_center=optical_center)

    @classmethod
    def from_chessboard_images(
        cls,
        image_paths: List[str],
        board_size: Tuple[int, int] = (9, 6),
        square_size_mm: float = 25.0
    ) -> Tuple[CameraCalibrator, float]:
        """
        Calibrate camera intrinsics from standard OpenCV chessboard pattern images.

        Args:
            image_paths: List of file paths to chessboard calibration images.
            board_size: Inner corner grid dimensions (cols, rows), e.g. (9, 6).
            square_size_mm: Physical side length of each chessboard square in mm.

        Returns:
            Tuple[CameraCalibrator, float]: Calibrator instance and RMS reprojection error.
        """
        objp = np.zeros((board_size[0] * board_size[1], 3), np.float32)
        objp[:, :2] = np.mgrid[0:board_size[0], 0:board_size[1]].T.reshape(-1, 2) * square_size_mm

        objpoints = []
        imgpoints = []
        img_shape = None

        criteria = (cv2.TERM_CRITERIA_EPS + cv2.TERM_CRITERIA_MAX_ITER, 30, 0.001)

        for path in image_paths:
            img = read_image(path, to_gray=True)
            if img_shape is None:
                img_shape = img.shape[::-1]

            ret, corners = cv2.findChessboardCorners(img, board_size, None)
            if ret:
                corners2 = cv2.cornerSubPix(img, corners, (11, 11), (-1, -1), criteria)
                imgpoints.append(corners2)
                objpoints.append(objp)

        if not objpoints:
            raise ValueError("No chessboard corners found in the provided images.")

        rms, mtx, dist, _, _ = cv2.calibrateCamera(objpoints, imgpoints, img_shape, None, None)
        fx = mtx[0, 0]
        fy = mtx[1, 1]
        f_avg = (fx + fy) / 2.0
        cx = mtx[0, 2]
        cy = mtx[1, 2]

        calibrator = cls(focal_length_px=f_avg, optical_center=(cx, cy), dist_coeffs=dist)
        return calibrator, rms

    def get_height_from_camera(self, detected_size_px: float, real_size_mm: float) -> float:
        """
        Calculate the working height (distance) from camera to object:
            Z (mm) = (focal_length_px * real_size_mm) / detected_size_px

        Args:
            detected_size_px: Apparent size of known object feature in image (pixels).
            real_size_mm: Actual physical size of the feature (mm).

        Returns:
            float: Estimated height Z in millimeters.
        """
        if detected_size_px <= 0:
            raise ValueError("detected_size_px must be positive")
        return (self.focal_length_px * real_size_mm) / detected_size_px

    def get_pixels_per_mm(self, height_mm: float) -> float:
        """
        Get the image resolution ratio (pixels per millimeter) at distance height_mm:
            pixels_per_mm = focal_length_px / height_mm

        Args:
            height_mm: Distance from camera lens to object plane in mm.

        Returns:
            float: Pixels per mm.
        """
        if height_mm <= 0:
            raise ValueError("height_mm must be positive")
        return self.focal_length_px / height_mm

    def pixel_to_mm(
        self,
        points_px: np.ndarray,
        height_mm: float,
        origin_px: Optional[Tuple[float, float]] = None
    ) -> np.ndarray:
        """
        Convert 2D pixel coordinates (x, y) to physical XY coordinates in millimeters:
            X_mm = (x_px - origin_x) / pixels_per_mm
            Y_mm = (y_px - origin_y) / pixels_per_mm

        Args:
            points_px: Array of points (N, 2).
            height_mm: Height from camera to object in mm.
            origin_px: Coordinate origin in pixel space (e.g. (0, 0) or optical center).
                       If None, (0, 0) is used.

        Returns:
            np.ndarray: Array of physical coordinates in mm (N, 2).
        """
        ppm = self.get_pixels_per_mm(height_mm)
        pts = np.asarray(points_px, dtype=np.float64).reshape(-1, 2)
        if origin_px is not None:
            pts = pts - np.array(origin_px, dtype=np.float64)
        return pts / ppm


def get_height_from_camera(
    detected_size_px: float,
    real_size_mm: float,
    focal_length_px: float
) -> float:
    """
    Convenience functional helper to calculate height from camera to object:
        Z = (focal_length_px * real_size_mm) / detected_size_px
    """
    if detected_size_px <= 0:
        raise ValueError("detected_size_px must be positive")
    return (focal_length_px * real_size_mm) / detected_size_px


# =====================================================================
# 4. Dilate Edge to Physical Width (4 mm)
# =====================================================================

def dilate_edge_to_physical_width(
    edge_mask: np.ndarray,
    height_mm: float,
    focal_length_px: float,
    target_width_mm: float = 4.0
) -> Tuple[np.ndarray, int, float]:
    """
    Dilate the detected edge mask so that the resulting edge thickness
    corresponds precisely to target_width_mm (4.0 mm) in the real world.

    Kernel size derivation:
        pixels_per_mm = focal_length_px / height_mm
        kernel_size_px = round(target_width_mm * pixels_per_mm)

    An elliptical structuring element is used to ensure uniform, isotropic
    dilation in all directions around the original edge.

    Args:
        edge_mask: Binary edge image (uint8, 0 or 255).
        height_mm: Height / distance from camera to object plane (mm).
        focal_length_px: Camera focal length in pixels.
        target_width_mm: Desired physical width of the dilated edge in mm (default: 4.0 mm).

    Returns:
        Tuple[np.ndarray, int, float]:
            - dilated_mask: Binary mask after 4mm dilation.
            - kernel_size_px: Diameter of the structuring element in pixels.
            - pixels_per_mm: Scale factor at this height.
    """
    if height_mm <= 0:
        raise ValueError("height_mm must be positive")
    if focal_length_px <= 0:
        raise ValueError("focal_length_px must be positive")
    if target_width_mm <= 0:
        raise ValueError("target_width_mm must be positive")

    pixels_per_mm = focal_length_px / height_mm
    kernel_size_px = max(1, int(round(target_width_mm * pixels_per_mm)))

    # Ensure kernel_size_px is odd so the structuring element has an exact center pixel
    if kernel_size_px % 2 == 0:
        kernel_size_px += 1

    kernel = cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (kernel_size_px, kernel_size_px))
    dilated_mask = cv2.dilate(edge_mask, kernel, iterations=1)

    return dilated_mask, kernel_size_px, pixels_per_mm


# =====================================================================
# 5. Second Canny Edge Detection (Extract Two Lines)
# =====================================================================

def detect_two_lines_canny(
    dilated_mask: np.ndarray,
    low_threshold: int = 50,
    high_threshold: int = 150
) -> np.ndarray:
    """
    Apply Canny edge detection to the dilated edge mask to extract the two
    outer boundaries of the 4mm-wide band (splitting the single edge into two edges).

    Args:
        dilated_mask: Binary mask with 4mm wide dilated edge (values 0 and 255).
        low_threshold: Canny lower threshold.
        high_threshold: Canny upper threshold.

    Returns:
        np.ndarray: Binary edge map containing the two separated lines.
    """
    # dilated_mask is already binary, Canny will cleanly detect both borders
    edges = cv2.Canny(dilated_mask, threshold1=low_threshold, threshold2=high_threshold)
    return edges


def separate_lines(
    two_lines_mask: np.ndarray,
    min_length_px: int = 15
) -> List[np.ndarray]:
    """
    Extract and separate distinct line contours from the two-line Canny edge map.
    Handles both:
      1. Closed ribbons (e.g. outer perimeter and inner perimeter of a dilated closed edge).
      2. Open dilated ribbons / capsules (splitting the capsule contour into its two opposing long flanks).

    Args:
        two_lines_mask: Binary edge image from detect_two_lines_canny.
        min_length_px: Minimum number of contour points required.

    Returns:
        List[np.ndarray]: List of point arrays, each of shape (N, 2) in (x, y) format.
    """
    contours, hierarchy = cv2.findContours(
        two_lines_mask,
        mode=cv2.RETR_TREE,
        method=cv2.CHAIN_APPROX_NONE
    )

    if not contours or hierarchy is None:
        return []

    hierarchy = hierarchy[0]

    # Filter out redundant 1-pixel stroke inner contours:
    # A 1-pixel Canny line produces an outer and an inner contour with nearly identical area.
    # Keep top-level contours and significant nested hole contours.
    unique_contours = []
    seen_areas = []

    for i, c in enumerate(contours):
        pts = c.reshape(-1, 2)
        if len(pts) < min_length_px:
            continue
        area = cv2.contourArea(c)

        # Check if this contour is a 1-pixel stroke duplicate of an already accepted one
        is_duplicate = False
        for prev_area in seen_areas:
            if prev_area > 0 and abs(area - prev_area) / max(area, prev_area) < 0.05:
                is_duplicate = True
                break

        if not is_duplicate:
            unique_contours.append(pts)
            seen_areas.append(area)

    # Case 1: Multiple distinct boundaries detected (e.g. outer ring & inner ring)
    if len(unique_contours) >= 2:
        return unique_contours[:2]

    # Case 2: A single closed contour representing an open edge dilated into a capsule
    if len(unique_contours) == 1:
        pts = unique_contours[0]
        n = len(pts)
        if n >= 2 * min_length_px:
            # Subsample to efficiently find the two most distant points (the capsule turnaround caps)
            step = max(1, n // 100)
            sub = pts[::step]
            diffs = sub[:, None, :] - sub[None, :, :]
            dists_sq = np.sum(diffs ** 2, axis=2)
            i_sub, j_sub = np.unravel_index(np.argmax(dists_sq), dists_sq.shape)

            p1, p2 = sub[i_sub], sub[j_sub]
            idx1 = int(np.argmin(np.sum((pts - p1) ** 2, axis=1)))
            idx2 = int(np.argmin(np.sum((pts - p2) ** 2, axis=1)))

            i_start = min(idx1, idx2)
            i_end = max(idx1, idx2)

            side1 = pts[i_start:i_end]
            side2 = np.concatenate([pts[i_end:], pts[:i_start]], axis=0)

            result = []
            if len(side1) >= min_length_px:
                result.append(side1)
            if len(side2) >= min_length_px:
                result.append(side2)
            return result

    return unique_contours


# =====================================================================
# 6. Parametric Curve Regression
# =====================================================================

def sort_contour_points(points: np.ndarray) -> np.ndarray:
    """
    Sort a set of 2D points into a continuous sequential line trajectory
    using nearest-neighbor ordering.

    Args:
        points: (N, 2) array of (x, y) points.

    Returns:
        np.ndarray: (N, 2) sorted continuous points.
    """
    pts = np.asarray(points, dtype=np.float64).reshape(-1, 2)
    n = len(pts)
    if n <= 2:
        return pts

    # Find the two most distant points as candidate endpoints
    # To be fast and robust: project onto the 1st principal component
    mean = np.mean(pts, axis=0)
    centered = pts - mean
    _, _, vt = np.linalg.svd(centered)
    pc1 = vt[0]
    proj = np.dot(centered, pc1)
    start_idx = int(np.argmin(proj))

    unvisited = set(range(n))
    unvisited.remove(start_idx)
    ordered = [pts[start_idx]]

    current_pt = pts[start_idx]
    while unvisited:
        rem_indices = list(unvisited)
        rem_pts = pts[rem_indices]
        dists_sq = np.sum((rem_pts - current_pt) ** 2, axis=1)
        best_local_idx = int(np.argmin(dists_sq))
        best_global_idx = rem_indices[best_local_idx]

        unvisited.remove(best_global_idx)
        current_pt = pts[best_global_idx]
        ordered.append(current_pt)

    return np.array(ordered, dtype=np.float64)


def regress_edge_path(
    line_points: np.ndarray,
    degree: int = 3,
    num_samples: int = 100
) -> Tuple[np.ndarray, Dict[str, Any]]:
    """
    Perform parametric polynomial curve regression on a line/edge:
        x(t) = P_x(t)
        y(t) = P_y(t)
    where t in [0, 1] is the normalized cumulative arc length along the curve.

    Parametric regression avoids vertical/steep slope singularities (dy/dx -> inf),
    allowing smooth path planning for vertical, horizontal, diagonal, and curved lines.

    Args:
        line_points: (N, 2) array of (x, y) contour or edge points.
        degree: Degree of the polynomial fit (e.g. 1 for straight lines, 2 or 3 for curves).
        num_samples: Number of equidistant waypoints to generate along the regressed path.

    Returns:
        Tuple[np.ndarray, Dict[str, Any]]:
            - smooth_path: (num_samples, 2) array of regressed (x, y) coordinates.
            - fit_info: Dictionary containing polynomial coefficients, arc length, and RMSE.
    """
    ordered_pts = sort_contour_points(line_points)
    n = len(ordered_pts)

    if n < degree + 1:
        degree = max(1, n - 1)

    # Calculate cumulative arc length
    diffs = np.diff(ordered_pts, axis=0)
    segment_lengths = np.hypot(diffs[:, 0], diffs[:, 1])
    arc_lengths = np.insert(np.cumsum(segment_lengths), 0, 0.0)
    total_length = arc_lengths[-1]

    if total_length < 1e-6:
        # Degenerate case: all points are identical
        smooth_path = np.tile(ordered_pts[0], (num_samples, 1))
        return smooth_path, {
            "degree": degree,
            "poly_x": np.array([ordered_pts[0, 0]]),
            "poly_y": np.array([ordered_pts[0, 1]]),
            "total_arc_length": 0.0,
            "rmse": 0.0
        }

    # Normalized parameter t in [0, 1]
    t = arc_lengths / total_length

    # Polynomial fitting for x(t) and y(t)
    poly_x = np.polyfit(t, ordered_pts[:, 0], deg=degree)
    poly_y = np.polyfit(t, ordered_pts[:, 1], deg=degree)

    # Evaluate fitted curve at evenly spaced t in [0, 1]
    t_eval = np.linspace(0.0, 1.0, num_samples)
    x_smooth = np.polyval(poly_x, t_eval)
    y_smooth = np.polyval(poly_y, t_eval)
    smooth_path = np.column_stack([x_smooth, y_smooth])

    # Compute Root Mean Square Error (RMSE) on original points
    x_pred = np.polyval(poly_x, t)
    y_pred = np.polyval(poly_y, t)
    residuals_sq = (ordered_pts[:, 0] - x_pred) ** 2 + (ordered_pts[:, 1] - y_pred) ** 2
    rmse = float(np.sqrt(np.mean(residuals_sq)))

    fit_info = {
        "degree": degree,
        "poly_x": poly_x,
        "poly_y": poly_y,
        "total_arc_length": float(total_length),
        "rmse": rmse
    }

    return smooth_path, fit_info


# =====================================================================
# 7. G-Code Generation
# =====================================================================

def generate_gcode(
    paths_mm: List[np.ndarray],
    feedrate_dispense: float = 1500.0,
    feedrate_travel: float = 2500.0,
    z_travel: float = 5.0,
    z_dispense: float = 0.5,
    extrusion_per_mm: float = 0.05
) -> str:
    """
    Generate G-code for an XY-axis glue dispensing machine (compatible with Marlin/MKS Gen L).

    Args:
        paths_mm: List of (N, 2) arrays with physical machine coordinates (X, Y) in mm.
        feedrate_dispense: Dispensing feedrate in mm/min (default: 1500).
        feedrate_travel: Rapid travel feedrate in mm/min (default: 2500).
        z_travel: Clearance height above workpiece during transit (mm).
        z_dispense: Operating dispensing height (mm).
        extrusion_per_mm: Extruder advance amount (E) per mm of XY movement.

    Returns:
        str: Generated G-code program string.
    """
    lines = [
        "; ==================================================",
        "; Glue Dispensing Toolpath Generated by pathplanning.py",
        f"; Total paths: {len(paths_mm)}",
        "; ==================================================",
        "G90             ; Absolute positioning mode",
        "M302 S0         ; Allow cold extrusion",
        "G92 E0          ; Reset extruder position",
        f"G1 Z{z_travel:.2f} F{feedrate_travel:.0f} ; Raise to clearance height",
    ]

    total_e = 0.0

    for path_idx, path in enumerate(paths_mm):
        if len(path) == 0:
            continue

        lines.append(f"\n; --- Begin Path {path_idx + 1} ({len(path)} waypoints) ---")
        start_x, start_y = path[0]

        # Rapid move to path start at safe Z
        lines.append(f"G1 X{start_x:.3f} Y{start_y:.3f} F{feedrate_travel:.0f}")
        # Lower dispenser to workpiece
        lines.append(f"G1 Z{z_dispense:.2f} F1000")

        # Dispense along waypoints
        for i in range(1, len(path)):
            x, y = path[i]
            dx = x - path[i - 1][0]
            dy = y - path[i - 1][1]
            dist = math.hypot(dx, dy)
            de = dist * extrusion_per_mm
            total_e += de
            lines.append(f"G1 X{x:.3f} Y{y:.3f} E{total_e:.3f} F{feedrate_dispense:.0f}")

        # Lift dispenser
        lines.append(f"G1 Z{z_travel:.2f} F1000")

    lines.append("\n; Program End")
    lines.append(f"G1 Z{z_travel:.2f} F{feedrate_travel:.0f}")
    lines.append("G28 X Y         ; Return home")
    lines.append("M84             ; Disable stepper motors")

    return "\n".join(lines)


# =====================================================================
# 8. Complete Path Planning Pipeline
# =====================================================================

class PathPlanningResult:
    """Contains all intermediate and final outputs of the path planning pipeline."""

    def __init__(
        self,
        original_image: np.ndarray,
        first_canny_edges: np.ndarray,
        dilated_mask: np.ndarray,
        two_lines_canny: np.ndarray,
        separated_lines_px: List[np.ndarray],
        regressed_paths_px: List[np.ndarray],
        regressed_paths_mm: List[np.ndarray],
        height_mm: float,
        pixels_per_mm: float,
        kernel_size_px: int,
        gcode: str
    ):
        self.original_image = original_image
        self.first_canny_edges = first_canny_edges
        self.dilated_mask = dilated_mask
        self.two_lines_canny = two_lines_canny
        self.separated_lines_px = separated_lines_px
        self.regressed_paths_px = regressed_paths_px
        self.regressed_paths_mm = regressed_paths_mm
        self.height_mm = height_mm
        self.pixels_per_mm = pixels_per_mm
        self.kernel_size_px = kernel_size_px
        self.gcode = gcode


def plan_edge_paths(
    image: np.ndarray,
    calibrator: CameraCalibrator,
    height_mm: Optional[float] = None,
    detected_feature_size_px: Optional[float] = None,
    real_feature_size_mm: Optional[float] = None,
    target_width_mm: float = 4.0,
    canny1_low: int = 50,
    canny1_high: int = 150,
    canny2_low: int = 50,
    canny2_high: int = 150,
    regression_degree: int = 3,
    num_waypoints: int = 100
) -> PathPlanningResult:
    """
    Executes the full path planning pipeline:
      1. Detect edges with Canny.
      2. Determine camera-to-object height.
      3. Dilate the edge to physical width of 4mm.
      4. Detect two boundary lines using Canny on the dilated mask.
      5. Separate and regress both lines with parametric polynomials.
      6. Convert to mm and generate G-code.

    Args:
        image: Input image (BGR or grayscale).
        calibrator: CameraCalibrator instance.
        height_mm: Direct height from camera to object (mm).
                   If None, calculated from detected_feature_size_px and real_feature_size_mm.
        detected_feature_size_px: Size of a known reference feature in pixels.
        real_feature_size_mm: Physical size of known reference feature in mm.
        target_width_mm: Target dilation width in mm (default 4.0 mm).
        canny1_low: Lower threshold for 1st Canny edge detector.
        canny1_high: Upper threshold for 1st Canny edge detector.
        canny2_low: Lower threshold for 2nd Canny edge detector.
        canny2_high: Upper threshold for 2nd Canny edge detector.
        regression_degree: Polynomial degree for curve regression.
        num_waypoints: Number of waypoints along each regressed path.

    Returns:
        PathPlanningResult containing all images, paths, and G-code.
    """
    # 1. Height estimation
    if height_mm is None:
        if detected_feature_size_px is None or real_feature_size_mm is None:
            raise ValueError("Must provide either height_mm or (detected_feature_size_px, real_feature_size_mm).")
        height_mm = calibrator.get_height_from_camera(detected_feature_size_px, real_feature_size_mm)

    # 2. Stage 1: Detect edge using Canny
    edges1 = detect_edges_canny(image, low_threshold=canny1_low, high_threshold=canny1_high)

    # 3. Dilate edge based on height so width = 4.0 mm
    dilated, kernel_px, ppm = dilate_edge_to_physical_width(
        edge_mask=edges1,
        height_mm=height_mm,
        focal_length_px=calibrator.focal_length_px,
        target_width_mm=target_width_mm
    )

    # 4. Stage 2: Detect two lines using Canny on dilated mask
    edges2 = detect_two_lines_canny(dilated, low_threshold=canny2_low, high_threshold=canny2_high)

    # 5. Separate into two distinct lines
    raw_lines = separate_lines(edges2)

    # 6. Regress each line
    regressed_px = []
    regressed_mm = []

    for line in raw_lines:
        smooth_px, _ = regress_edge_path(line, degree=regression_degree, num_samples=num_waypoints)
        regressed_px.append(smooth_px)
        smooth_mm = calibrator.pixel_to_mm(smooth_px, height_mm=height_mm)
        regressed_mm.append(smooth_mm)

    # 7. Generate G-code
    gcode = generate_gcode(regressed_mm)

    return PathPlanningResult(
        original_image=image,
        first_canny_edges=edges1,
        dilated_mask=dilated,
        two_lines_canny=edges2,
        separated_lines_px=raw_lines,
        regressed_paths_px=regressed_px,
        regressed_paths_mm=regressed_mm,
        height_mm=height_mm,
        pixels_per_mm=ppm,
        kernel_size_px=kernel_px,
        gcode=gcode
    )


# =====================================================================
# 9. Visualization & Collage
# =====================================================================

def create_pipeline_visualization(result: PathPlanningResult) -> np.ndarray:
    """
    Build a 2x2 comparison collage displaying each stage of the pipeline:
      [0, 0] Original Image with Overlay Paths
      [0, 1] 1st Canny Edge Detection
      [1, 0] 4mm Dilated Edge Mask
      [1, 1] 2nd Canny Edge Detection (Two Lines) + Regressed Paths
    """
    h, w = result.original_image.shape[:2]

    # Panel 1: Original image with regressed trajectories overlaid
    if result.original_image.ndim == 2:
        panel1 = cv2.cvtColor(result.original_image, cv2.COLOR_GRAY2BGR)
    else:
        panel1 = result.original_image.copy()

    colors = [(0, 0, 255), (255, 0, 0)]  # Red for Line 1, Blue for Line 2
    for idx, path in enumerate(result.regressed_paths_px):
        color = colors[idx % len(colors)]
        pts = np.int32(path).reshape(-1, 1, 2)
        cv2.polylines(panel1, [pts], False, color, 2, cv2.LINE_AA)
        if len(pts) > 0:
            cv2.circle(panel1, tuple(pts[0][0]), 4, (0, 255, 0), -1)  # Green start dot

    cv2.putText(panel1, "1. Input & Regressed Paths", (15, 25),
                cv2.FONT_HERSHEY_SIMPLEX, 0.65, (0, 255, 255), 2)

    # Panel 2: 1st Canny
    panel2 = cv2.cvtColor(result.first_canny_edges, cv2.COLOR_GRAY2BGR)
    cv2.putText(panel2, "2. Canny Edge (Stage 1)", (15, 25),
                cv2.FONT_HERSHEY_SIMPLEX, 0.65, (0, 255, 0), 2)

    # Panel 3: Dilated Edge (4mm)
    panel3 = cv2.cvtColor(result.dilated_mask, cv2.COLOR_GRAY2BGR)
    cv2.putText(panel3, f"3. Dilated Mask (Width = 4mm, {result.kernel_size_px}px)", (15, 25),
                cv2.FONT_HERSHEY_SIMPLEX, 0.65, (255, 255, 0), 2)
    cv2.putText(panel3, f"Height = {result.height_mm:.1f}mm | {result.pixels_per_mm:.2f} px/mm",
                (15, 50), cv2.FONT_HERSHEY_SIMPLEX, 0.55, (200, 200, 200), 1)

    # Panel 4: 2nd Canny & Regressed Lines
    panel4 = cv2.cvtColor(result.two_lines_canny, cv2.COLOR_GRAY2BGR)
    for idx, path in enumerate(result.regressed_paths_px):
        color = colors[idx % len(colors)]
        pts = np.int32(path).reshape(-1, 1, 2)
        cv2.polylines(panel4, [pts], False, color, 2, cv2.LINE_AA)

    cv2.putText(panel4, f"4. Canny Stage 2: {len(result.regressed_paths_px)} Lines", (15, 25),
                cv2.FONT_HERSHEY_SIMPLEX, 0.65, (0, 200, 255), 2)

    # Combine into 2x2 grid
    row1 = np.hstack([panel1, panel2])
    row2 = np.hstack([panel3, panel4])
    collage = np.vstack([row1, row2])

    return collage


# =====================================================================
# 10. Synthetic Test Image Generator (for Demos & Unit Testing)
# =====================================================================

def create_synthetic_test_image(
    width: int = 640,
    height: int = 480,
    curve_type: str = "curved"
) -> np.ndarray:
    """
    Generate a synthetic workpiece image with a clean edge for testing.

    Args:
        width: Image width in pixels.
        height: Image height in pixels.
        curve_type: 'straight' or 'curved'.

    Returns:
        np.ndarray: Synthetic BGR image.
    """
    img = np.full((height, width, 3), 40, dtype=np.uint8)  # dark background

    # Draw bright workpiece shape
    if curve_type == "curved":
        pts = []
        for x in range(100, 540):
            # Smooth sine wave boundary
            y = int(240 + 70 * math.sin((x - 100) / 70.0))
            pts.append([x, y])

        polygon = [[100, 400]] + pts + [[540, 400]]
        cv2.fillPoly(img, [np.array(polygon, dtype=np.int32)], (210, 210, 210))
    else:
        # Diagonal straight edge workpiece
        polygon = np.array([[120, 100], [520, 360], [520, 420], [120, 420]], dtype=np.int32)
        cv2.fillPoly(img, [polygon], (210, 210, 210))

    # Add light blur to mimic real camera sensor
    img = cv2.GaussianBlur(img, (3, 3), 0)
    return img


# =====================================================================
# Main CLI Entry Point
# =====================================================================

def main():
    parser = argparse.ArgumentParser(description="Path planning for XY-axis glue dispensing by edge regression.")
    parser.add_argument("image_pos", nargs="?", default=None,
                        help="Path or filename of input image (positional argument).")
    parser.add_argument("--image", "-i", nargs="?", const=None, default=None,
                        help="Path or filename of input image.")
    parser.add_argument("--imgdir", "-d", type=str, default=None,
                        help=f"Directory containing images, or path to an image file (default: {IMGDIR}).") # type: ignore
    parser.add_argument("--height", type=float, default=150.0,
                        help="Camera-to-object height in mm (default: 150.0).")
    parser.add_argument("--focal-length", type=float, default=800.0,
                        help="Camera focal length in pixels (default: 800.0).")
    parser.add_argument("--width-mm", type=float, default=4.0,
                        help="Desired edge dilation width in mm (default: 4.0).")
    parser.add_argument("--degree", type=int, default=3,
                        help="Polynomial regression degree (default: 3).")
    parser.add_argument("--save-vis", type=str, default="pathplanning_result.png",
                        help="Output path for pipeline visualization.")
    parser.add_argument("--save-gcode", type=str, default="toolpath.gcode",
                        help="Output path for generated G-code.")
    parser.add_argument("--demo", action="store_true",
                        help="Run self-contained demo on synthetic image.")

    args = parser.parse_args()

    # Determine image path from positional, --image, or --imgdir
    image_input = args.image or args.image_pos

    # If --imgdir was passed as a direct file path (e.g. user passed screenshot path to --imgdir)
    if args.imgdir:
        if os.path.isfile(args.imgdir):
            if not image_input:
                image_input = args.imgdir
            set_image_dir(os.path.dirname(args.imgdir)) # type: ignore
        elif os.path.isdir(args.imgdir):
            set_image_dir(args.imgdir) # type: ignore
        else:
            set_image_dir(args.imgdir) # type: ignore
        print(f"Using IMGDIR: {get_image_dir()}") # type: ignore

    # Load or generate image
    if image_input:
        print(f"Loading image '{image_input}'...")
        img = read_image(image_input)
    else:
        print("No input image specified. Generating synthetic workpiece image for demo...")
        img = create_synthetic_test_image(curve_type="curved")

    # Initialize Camera Calibrator
    calibrator = CameraCalibrator(focal_length_px=args.focal_length)
    print(f"Calibrator initialized: focal_length = {calibrator.focal_length_px:.1f}px")
    print(f"Working distance (height) = {args.height:.1f} mm")

    # Run path planning
    result = plan_edge_paths(
        image=img,
        calibrator=calibrator,
        height_mm=args.height,
        target_width_mm=args.width_mm,
        regression_degree=args.degree
    )

    print("\n=== Path Planning Results ===")
    print(f"Pixels per mm: {result.pixels_per_mm:.3f} px/mm")
    print(f"Dilation kernel: {result.kernel_size_px} px (corresponds to {args.width_mm:.1f} mm)")
    print(f"Detected lines: {len(result.regressed_paths_px)}")

    for i, (path_px, path_mm) in enumerate(zip(result.regressed_paths_px, result.regressed_paths_mm)):
        dx = path_mm[-1, 0] - path_mm[0, 0]
        dy = path_mm[-1, 1] - path_mm[0, 1]
        print(f"  Line {i + 1}: {len(path_mm)} waypoints, start=({path_mm[0, 0]:.1f}, {path_mm[0, 1]:.1f}) mm, "
              f"end=({path_mm[-1, 0]:.1f}, {path_mm[-1, 1]:.1f}) mm")

    # Save visualization
    vis = create_pipeline_visualization(result)
    cv2.imwrite(args.save_vis, vis)
    print(f"Pipeline visualization saved to: {args.save_vis}")

    # Save G-code
    with open(args.save_gcode, "w") as f:
        f.write(result.gcode)
    print(f"G-code toolpath saved to: {args.save_gcode}")
    print("\nDone!")


if __name__ == "__main__":
    main()

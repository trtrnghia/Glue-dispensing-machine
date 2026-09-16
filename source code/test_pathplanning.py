import unittest
import numpy as np # type: ignore
import os
import cv2 # type: ignore

from pathplanning import (
    read_image,
    detect_edges_canny,
    CameraCalibrator,
    get_height_from_camera,
    dilate_edge_to_physical_width,
    detect_two_lines_canny,
    separate_lines,
    regress_edge_path,
    generate_gcode,
    plan_edge_paths,
    create_synthetic_test_image,
)


class TestPathPlanning(unittest.TestCase):

    def setUp(self):
        self.calibrator = CameraCalibrator(focal_length_px=800.0)
        self.height_mm = 150.0

    def test_height_estimation_and_ppm(self):
        # f = 800px, real_size = 30mm, detected_size = 160px
        # Z = 800 * 30 / 160 = 150mm
        z = get_height_from_camera(detected_size_px=160.0, real_size_mm=30.0, focal_length_px=800.0)
        self.assertAlmostEqual(z, 150.0, places=3)

        ppm = self.calibrator.get_pixels_per_mm(height_mm=150.0)
        self.assertAlmostEqual(ppm, 800.0 / 150.0, places=3)

    def test_dilate_edge_to_physical_width(self):
        # Create an image with a single horizontal line
        mask = np.zeros((100, 100), dtype=np.uint8)
        mask[50, 20:80] = 255

        dilated, k_px, ppm = dilate_edge_to_physical_width(
            edge_mask=mask,
            height_mm=100.0,
            focal_length_px=1000.0,
            target_width_mm=4.0
        )
        # ppm = 1000 / 100 = 10 px/mm
        # 4mm -> 40 px kernel (adjusted to odd: 41 px)
        self.assertEqual(k_px, 41)
        self.assertAlmostEqual(ppm, 10.0, places=3)

        # Check that dilated mask has thickness around 41 px
        col = dilated[:, 50]
        nonzero = np.where(col > 0)[0]
        thickness = nonzero[-1] - nonzero[0] + 1
        self.assertEqual(thickness, 41)

    def test_canny_dual_lines_on_dilated_edge(self):
        # Single horizontal line
        mask = np.zeros((150, 150), dtype=np.uint8)
        mask[75, 30:120] = 255

        dilated, _, _ = dilate_edge_to_physical_width(
            edge_mask=mask,
            height_mm=100.0,
            focal_length_px=1000.0,
            target_width_mm=4.0
        )
        edges2 = detect_two_lines_canny(dilated)

        # In column 75, we should see two distinct edge transitions
        col = edges2[:, 75]
        edge_y = np.where(col > 0)[0]
        # Should detect top and bottom edges of the dilated ribbon
        self.assertTrue(len(edge_y) >= 2)
        dist_px = edge_y[-1] - edge_y[0]
        # Distance should match the dilation width (approx 40 px)
        self.assertTrue(38 <= dist_px <= 42)

    def test_parametric_regression(self):
        # Generate noisy parabolic curve: y = 0.005 * x^2 + 50
        x = np.linspace(20, 120, 100)
        y = 0.005 * (x ** 2) + 50
        pts = np.column_stack([x, y])

        smooth_path, fit_info = regress_edge_path(pts, degree=2, num_samples=50)
        self.assertEqual(smooth_path.shape, (50, 2))
        self.assertLess(fit_info["rmse"], 1.0)
        self.assertGreater(fit_info["total_arc_length"], 100.0)

    def test_gcode_generation(self):
        path1 = np.array([[10.0, 20.0], [15.0, 25.0], [20.0, 30.0]])
        path2 = np.array([[12.0, 24.0], [17.0, 29.0], [22.0, 34.0]])
        gcode = generate_gcode([path1, path2])

        self.assertIn("G90", gcode)
        self.assertIn("G1 X10.000 Y20.000", gcode)
        self.assertIn("G1 X12.000 Y24.000", gcode)
        self.assertIn("M84", gcode)

    def test_read_image_nonexistent(self):
        with self.assertRaises(FileNotFoundError):
            read_image("non_existent_path_12345.png")

    def test_open_edge_capsule_separation_to_two_lines(self):
        # Create an open horizontal line edge
        mask = np.zeros((200, 300), dtype=np.uint8)
        cv2.line(mask, (50, 100), (250, 100), 255, 1)

        dilated, k_px, ppm = dilate_edge_to_physical_width(
            edge_mask=mask,
            height_mm=100.0,
            focal_length_px=1000.0,
            target_width_mm=4.0
        )
        edges2 = detect_two_lines_canny(dilated)
        lines = separate_lines(edges2)

        self.assertEqual(len(lines), 2)
        # Line 1 and Line 2 should have a vertical separation of approx 4mm (40px at 10px/mm)
        mean_y1 = np.mean(lines[0][:, 1])
        mean_y2 = np.mean(lines[1][:, 1])
        diff_y = abs(mean_y1 - mean_y2)
        self.assertTrue(36 <= diff_y <= 44, f"Expected ~40px separation, got {diff_y:.1f}px")

    def test_imgdir_resolution(self):
        import tempfile
        from pathplanning import set_image_dir, get_image_dir, IMGDIR # type: ignore

        with tempfile.TemporaryDirectory() as tmpdir:
            old_imgdir = get_image_dir()
            try:
                set_image_dir(tmpdir)
                self.assertEqual(get_image_dir(), os.path.normpath(tmpdir))

                # Create a sample image inside tmpdir
                test_file = "test_sample.png"
                img_path = os.path.join(tmpdir, test_file)
                cv2.imwrite(img_path, np.zeros((50, 50, 3), dtype=np.uint8))

                # read_image should find it using just the filename
                loaded = read_image(test_file)
                self.assertEqual(loaded.shape, (50, 50, 3))

                # Test explicit img_dir override
                loaded_override = read_image(test_file, img_dir=tmpdir) # type: ignore
                self.assertEqual(loaded_override.shape, (50, 50, 3))
            finally:
                set_image_dir(old_imgdir)


    def test_full_pipeline_synthetic(self):
        img = create_synthetic_test_image(curve_type="straight")
        result = plan_edge_paths(
            image=img,
            calibrator=self.calibrator,
            height_mm=self.height_mm,
            target_width_mm=4.0
        )
        self.assertGreater(len(result.regressed_paths_px), 0)
        self.assertGreater(result.pixels_per_mm, 0)
        self.assertGreater(result.kernel_size_px, 0)
        self.assertTrue(len(result.gcode) > 100)


if __name__ == "__main__":
    unittest.main()

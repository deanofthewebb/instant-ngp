"""Portable snapshot checks. Use synthetic bytes and temporary, isolated projects."""
import json
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "Tools"))
from private_ipad import assemble_private_content_project, make_private_project


class PrivatePackaging(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.base = Path(self.temp.name) / "base"
        self.base.mkdir()
        self.work = Path(self.temp.name) / "build"
        self.work.mkdir()
        self.revision = "R_" + "a" * 16
        self.profile = "12345678-90ab-cdef-0123-456789abcdef"
        self.write("LoreCoast.uproject", '{"FileVersion":3,"Plugins":[]}')
        self.write("Config/DefaultGame.ini", "[Game]\n")
        self.write("Config/DefaultEngine.ini", "[Engine]\n")
        self.write("Source/LoreCoast.Target.cs", "target")
        self.write("Content/Coast/Materials/Deck.uasset", "material")
        self.write("Content/Python/script.py", "script")
        self.write("Saved/PrivateExplorer/Source/Explorer.glb", "raw source")
        for role in ("Explorer", "Sibling"):
            mount = f"/LocalExplorer/{role}/{self.revision}/Meshes/"
            self.write(f"Saved/PrivateExplorer/{role}.txt", f"{mount}Mesh.Mesh\n{mount}Walk.Walk\n52.0\n")
            self.write(f"Saved/PrivateExplorer/{role}.display", role)
            for name in ("Mesh.uasset", "Walk.uasset", "Face.uasset", "source.png"):
                self.write(f"Saved/PrivateExplorer/Content/{role}/{self.revision}/Meshes/{name}", name)
            self.write(f"Saved/PrivateExplorer/Content/{role}/R_bbbbbbbbbbbbbbbb/Old.uasset", "old")

    def write(self, name, value):
        path = self.base / name
        path.parent.mkdir(exist_ok=True, parents=True)
        path.write_text(value)

    def test_only_active_cooked_package_sources_enter_isolate(self):
        path = make_private_project(self.base, self.work, self.profile)
        out = path.parent
        self.assertEqual([], json.loads((self.base / path.name).read_text())["Plugins"])
        self.assertFalse((self.base / "Plugins").exists())
        self.assertEqual((self.base / "Config/DefaultEngine.ini").read_text(), "[Engine]\n")
        self.assertEqual(json.loads(path.read_text())["Plugins"], [{"Name": "LocalExplorer", "Enabled": True}])
        game = (out / "Config/DefaultGame.ini").read_text()
        self.assertIn('DirectoriesToAlwaysStageAsUFS=(Path="PrivateRoleData")', game)
        for role in ("Explorer", "Sibling"):
            self.assertIn(f"/LocalExplorer/{role}/{self.revision}", game)
            self.assertTrue((out / f"Plugins/LocalExplorer/Content/{role}/{self.revision}/Meshes/Face.uasset").is_file())
            self.assertTrue((out / f"Content/PrivateRoleData/{role}.display").is_file())
        ini = (out / "Config/DefaultEngine.ini").read_text()
        self.assertIn("bUseAutomaticCodeSigning=False", ini)
        self.assertIn(self.profile.upper(), ini)
        self.assertEqual([], [p for p in out.rglob("*") if p.suffix in (".glb", ".png", ".py") or p.stem == "Old"])

    def test_reject_wrong_role_and_unresolved_walk(self):
        self.write("Saved/PrivateExplorer/Explorer.txt", "/LocalExplorer/Sibling/X.X\n/X.X\n39\n")
        with self.assertRaises(ValueError):
            make_private_project(self.base, self.work, self.profile)
        self.assertFalse((self.work / "LoreCoast").exists())

    def test_cook_snapshot_preserves_engine_settings(self):
        project = assemble_private_content_project(self.base, self.work)
        self.assertEqual((project.parent / "Config/DefaultEngine.ini").read_bytes(),
                         (self.base / "Config/DefaultEngine.ini").read_bytes())
        config = (project.parent / "Config/DefaultGame.ini").read_text()
        for role in ("Explorer", "Sibling"):
            self.assertIn(f'/LocalExplorer/{role}/{self.revision}', config)

    def test_invalid_profile_blocks_signed_snapshot_before_writing(self):
        with self.assertRaises(ValueError):
            make_private_project(self.base, self.work, "")
        self.assertFalse((self.work / "LoreCoast").exists())

    def test_missing_walk_blocks_snapshot(self):
        (self.base / f"Saved/PrivateExplorer/Content/Sibling/{self.revision}/Meshes/Walk.uasset").unlink()
        with self.assertRaises(ValueError):
            make_private_project(self.base, self.work, self.profile)
        self.assertFalse((self.work / "LoreCoast").exists())


if __name__ == "__main__":
    unittest.main()

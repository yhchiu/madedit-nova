"""Exercise the actual workflow shell steps without a token or network access."""

import hashlib
import os
import shutil
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory
import unittest

import yaml

ROOT = Path(__file__).resolve().parents[1]
WORKFLOW = yaml.load((ROOT / ".github/workflows/release.yml").read_text(), Loader=yaml.BaseLoader)
JOBS = WORKFLOW["jobs"]


class ReleaseTest(unittest.TestCase):
    def setUp(self):
        work = TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.work = Path(work.name)
        self.env = dict(PATH=f"{self.work}:{os.defpath}", GITHUB_ENV=str(self.work / "env"),
                        GITHUB_EVENT_NAME="push", GITHUB_REF_NAME="v0.2.10",
                        GITHUB_SHA="built", GH_REPO="example/madedit-nova")
        for name in ("VERSION", "scripts/version.py", "configure", "debian/changelog",
                     "madedit-nova.spec", "madedit-nova-static.spec"):
            destination = self.work / name
            destination.parent.mkdir(exist_ok=True)
            shutil.copy(ROOT / name, destination)
        subprocess.run(["python3", "scripts/version.py", "set", "0.2.10"],
                       cwd=self.work, check=True, stdout=subprocess.DEVNULL)
        gh = self.work / "gh"
        gh.write_text("""#!/bin/bash
set -eu
case "$1" in
    api)
        [[ $2 == repos/example/madedit-nova/commits/tags/v0.2.10 ]]
        echo "${CURRENT_COMMIT:-built}" ;;
    release)
        printf '%s\\n' "$@" > published
        cat > notes ;;
    *) exit 1 ;;
esac
""")
        gh.chmod(0o755)

    def step(self, job, name, **env):
        command = next(s["run"] for s in JOBS[job]["steps"] if s.get("id") == name)
        return subprocess.run(["bash", "-eo", "pipefail", "-c", command], cwd=self.work,
                              env={**self.env, **env}, capture_output=True, text=True)

    def test_version_and_trigger(self):
        self.assertEqual(WORKFLOW["on"]["push"], {"tags": ["v[0-9]+.[0-9]+.[0-9]+"]})
        self.assertIn("github.event_name == 'push'", JOBS["publish"]["if"])
        self.assertEqual(JOBS["publish"]["needs"], "build")
        self.assertEqual(self.step("build", "version").returncode, 0)
        self.assertEqual((self.work / "env").read_text().splitlines(),
                         ["MADEDIT_TEST_BUILD=0", "PACKAGE_DIR=dist/release", "MADEDIT_VERSION=0.2.10"])
        for tag in ("v0.2.11", "v00.2.10", "v1.2", "v1.2.3-rc.1", "v1.2.3.4", "v1a2b3", "1.2.3"):
            self.assertNotEqual(self.step("build", "version", GITHUB_REF_NAME=tag).returncode, 0)
        self.assertEqual(self.step("build", "version", GITHUB_EVENT_NAME="workflow_dispatch").returncode, 0)
        self.assertEqual((self.work / "env").read_text().splitlines()[-3:],
                         ["MADEDIT_TEST_BUILD=1", "PACKAGE_DIR=dist/test-release", "MADEDIT_VERSION=0.0.0"])
        (self.work / "madedit-nova.spec").write_text("broken")
        self.assertNotEqual(self.step("build", "version").returncode, 0)

    def test_publish_only_complete_set_for_original_commit(self):
        packages = {}
        for entry in JOBS["build"]["strategy"]["matrix"]["include"]:
            target = entry["target"]
            suffixes = {
                "linux": (".deb", ".rpm", "-portable.tar.gz"),
                "windows": ("-setup.exe", "-portable.zip"),
                "macos": (".pkg", "-portable.zip"),
            }[target.split("-")[0]]
            for suffix in suffixes:
                name = "MadEditNova-0.2.10-" + target + suffix
                packages[name] = hashlib.sha256(name.encode()).hexdigest()
                (self.work / name).write_text(name)
        self.assertEqual(len(packages), 9)
        for readme in ("README.md", "README.zh-TW.md"):
            text = (ROOT / readme).read_text(encoding="utf-8")
            for name in packages:
                self.assertIn(f"`{name.split('-', 2)[2]}`", text, readme)
        (self.work / "unrelated.log").touch()
        published = self.work / "published"
        for name in packages:
            with self.subTest(name=name):
                path = self.work / name
                path.unlink()
                self.assertNotEqual(self.step("publish", "release").returncode, 0)
                path.touch()
                self.assertNotEqual(self.step("publish", "release").returncode, 0)
                self.assertFalse(published.exists())
                path.write_text(name)
        self.assertNotEqual(self.step("publish", "release", CURRENT_COMMIT="moved").returncode, 0)
        self.assertFalse(published.exists())

        result = self.step("publish", "release")
        self.assertEqual(result.returncode, 0, result.stderr)
        args = published.read_text().splitlines()
        self.assertEqual(args[:3], ["release", "create", "v0.2.10"])
        self.assertEqual(args[args.index("--title") + 1], "MadEdit Nova v0.2.10")
        self.assertCountEqual(args[3:args.index("--verify-tag")], [*packages, "SHA256SUMS"])
        self.assertCountEqual((self.work / "SHA256SUMS").read_text().splitlines(),
                              [f"{digest}  {name}" for name, digest in packages.items()])

    def test_retry_artifact_transfer_after_a_failed_attempt(self):
        uploads = [step for step in JOBS["build"]["steps"] if "upload-artifact" in step.get("uses", "")]
        self.assertEqual(len(uploads), 2)
        self.assertEqual(uploads[0]["id"], "upload")
        self.assertEqual(uploads[0]["continue-on-error"], "true")
        self.assertNotIn("overwrite", uploads[0]["with"])
        self.assertEqual(uploads[1]["if"], "steps.upload.outcome == 'failure'")
        self.assertEqual(uploads[1]["with"]["overwrite"], "true")
        for key in ("name", "path", "if-no-files-found", "compression-level", "retention-days"):
            self.assertEqual(uploads[1]["with"][key], uploads[0]["with"][key])
        wait = next(step for step in JOBS["build"]["steps"]
                    if step.get("name") == "Wait before retrying the package upload")
        self.assertEqual(wait["if"], "steps.upload.outcome == 'failure'")
        self.assertEqual(wait["run"], "sleep 90")

        downloads = [step for step in JOBS["publish"]["steps"] if "download-artifact" in step.get("uses", "")]
        self.assertEqual(len(downloads), 2)
        self.assertEqual(downloads[0]["id"], "download")
        self.assertEqual(downloads[0]["continue-on-error"], "true")
        self.assertEqual(downloads[1]["if"], "steps.download.outcome == 'failure'")
        for key in ("pattern", "merge-multiple", "path"):
            self.assertEqual(downloads[1]["with"][key], downloads[0]["with"][key])
        wait = next(step for step in JOBS["publish"]["steps"]
                    if step.get("name") == "Wait before retrying the package download")
        self.assertEqual(wait["if"], "steps.download.outcome == 'failure'")
        self.assertEqual(wait["run"], "sleep 90")


if __name__ == "__main__":
    unittest.main()

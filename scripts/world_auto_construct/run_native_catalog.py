"""Build the native terrain and run a bounded settlement pass for every map."""
import json
import os
import re
import shutil
import subprocess
from pathlib import Path

from plan_all_30 import build_catalog_plan

REPO = Path(__file__).resolve().parents[2]
ROOT = Path(os.environ["ANOMALIA_CATALOG_PROJECT_ROOT"]).resolve()
ENGINE = Path("C:/Program Files/Epic Games/UE_5.8/Engine")
SCRIPTS = REPO / "unreal/Scripts"


def write(path, data):
    path.write_text(json.dumps(data, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")


def run_editor(out, name, script, variables):
    report = out / (name + ".json")
    environment = dict(os.environ, **{key: str(value) for key, value in variables.items()})
    for key in ("ANOMALIA_NATIVE_MAP_REPORT", "ANOMALIA_AUTOBUILD_NATIVE_REPORT",
                "ANOMALIA_AUTO30_NATIVE_RELOAD_REPORT"):
        environment[key] = str(report)
    command = [
        str(ENGINE / "Binaries/Win64/UnrealEditor-Cmd.exe"),
        str(ROOT / "AnomaliaPrimeval.uproject"),
        f"-ExecutePythonScript={SCRIPTS / script}", "-unattended", "-nopause", "-nosound",
        "-nullrhi", f"-abslog={out / (name + '.log')}",
    ]
    with (out / (name + ".console.log")).open("wb") as console:
        result = subprocess.run(command, env=environment, stdout=console,
                                stderr=subprocess.STDOUT, timeout=1200)
    if not report.is_file():
        raise RuntimeError(f"{name}: Unreal exited {result.returncode} without a report")
    receipt = json.loads(report.read_text(encoding="utf-8-sig"))
    if result.returncode or receipt.get("error"):
        raise RuntimeError(receipt.get("error") or f"{name}: Unreal exited {result.returncode}")
    return receipt


def verify(out, world, terrain_only):
    return run_editor(out, "reopen-" + world["id"], "verify_autoconstruct_30_saved_native_actors.py", {
        "ANOMALIA_AUTO30_WORLD_PACKAGE": world["worldPackage"],
        "ANOMALIA_AUTO30_MAP_ID": world["id"],
        "ANOMALIA_AUTOBUILD_TERRAIN_ONLY": int(terrain_only),
    })


def build_world(out, master, manifest, world, profiles):
    ident = world["id"]
    package = world["worldPackage"]
    filename = ROOT / "Content/Maps" / (package.rsplit("/", 1)[-1] + ".umap")
    created = False
    if not filename.is_file():
        if package not in profiles:
            raise RuntimeError("Original map package missing and no native terrain profile exists")
        terrain = run_editor(out, "terrain-" + ident, "create_anomalia_missing_native_world_20261118.py", {
            "ANOMALIA_NEW_NATIVE_MAP_ID": profiles[package]["nativeId"],
            "ANOMALIA_ELEVEN_MAP_MANIFEST": manifest,
        })
        if not terrain["actualLandscapeSaved"] or not filename.is_file():
            raise RuntimeError("Native terrain was not saved")
        created = True
    if not world["requestedLocalities"]:
        verify(out, world, terrain_only=True)
        return "TERRAIN_REOPENED", created
    result = run_editor(out, "author-" + ident, "autoconstruct_30_native_city_road_phase1.py", {
        "ANOMALIA_AUTOBUILD_MASTER_PLAN": master,
        "ANOMALIA_AUTOBUILD_MAP_ID": ident,
        "ANOMALIA_AUTOBUILD_SITE_LIMIT": 2,
        "ANOMALIA_AUTOBUILD_ACTOR_LIMIT": 110,
    })
    if result["state"] not in {"PARTIAL_NATIVE_REAL_ASSETS_SAVED_UNPLAYTESTED",
                               "EXISTING_AUTOCONSTRUCTION_BATCHES_PRESERVED"}:
        raise RuntimeError(result["state"])
    verify(out, world, terrain_only=False)
    return result["state"], created


def main():
    if ROOT.drive.upper() != "E:" or not (ROOT / "AnomaliaPrimeval.uproject").is_file():
        raise RuntimeError("The catalog job requires a verified project on E:")
    out = Path(os.environ["ANOMALIA_CATALOG_RUN_DIR"])
    catalog = json.loads((REPO / "public/config/anomalia-map-catalog.json").read_text(encoding="utf-8-sig"))
    recovery = ROOT / "Content/Maps/PRIGIMALIA_KOLCHIEM_ORIGINS_FULL.umap"
    if recovery.is_file():
        for world in catalog["maps"]:
            if world["id"] == "kolchiem-origins-v1":
                world["originalUnrealPackage"] = "/Game/Maps/PRIGIMALIA_KOLCHIEM_ORIGINS_FULL"
    plan = build_catalog_plan(catalog)
    profiles = json.loads((REPO / "public/config/anomalia-catalog-native-terrain-profiles.json")
                          .read_text(encoding="utf-8-sig"))
    profile_by_package = {profile["packagePath"]: profile for profile in profiles["missingMaps"]}
    for world in plan["maps"]:
        if not re.fullmatch(r"[a-z0-9][a-z0-9-]*", world["id"]):
            raise ValueError(f"Invalid map ID {world['id']!r}")
        if not re.fullmatch(r"/Game/Maps/[A-Za-z0-9_]+", world["worldPackage"]):
            raise ValueError(f"Invalid map package {world['worldPackage']!r}")
        package = world["worldPackage"]
        if world["allowProceduralTerrain"] and package not in profile_by_package:
            width, height = (round(value) for value in world["worldSizeMeters"])
            profile = {"packagePath": package, "nativeId": package.rsplit("PRIGIMALIA_", 1)[-1],
                       "widthMeters": width, "heightMeters": height,
                       "proceduralSeed": world["seed"] % 1000001}
            profile_by_package[package] = profile
            profiles["missingMaps"].append(profile)
    master = out / "catalog-plan.json"
    manifest = out / "terrain-profiles.json"
    write(master, plan)
    write(manifest, profiles)
    selected = os.environ.get("ANOMALIA_CATALOG_MAP_IDS", "").split()
    by_id = {world["id"]: world for world in plan["maps"]}
    if unknown := set(selected) - by_id.keys():
        raise ValueError(f"Unknown catalog map IDs: {sorted(unknown)}")
    worlds = [by_id[ident] for ident in dict.fromkeys(selected)] if selected else plan["maps"]
    summary = {"catalogCount": plan["levelCount"], "selectedCount": len(worlds),
               "gameplayTested": False, "maps": []}
    for world in worlds:
        row = {"id": world["id"], "package": world["worldPackage"]}
        summary["maps"].append(row)
        if shutil.disk_usage(ROOT).free < 10 * 1024**3 or shutil.disk_usage("C:/").free < 5 * 1024**3:
            row.update(state="BLOCKED", reason="Insufficient remaining disk space on C: or the project volume")
        else:
            try:
                row["state"], row["terrainCreated"] = build_world(out, master, manifest, world, profile_by_package)
            except (RuntimeError, OSError, subprocess.SubprocessError, ValueError) as error:
                row.update(state="BLOCKED", reason=str(error))
        write(out / "catalog-summary.json", summary)
        print(json.dumps(row, ensure_ascii=True), flush=True)
    blocked = sum(row["state"] == "BLOCKED" for row in summary["maps"])
    if blocked:
        raise SystemExit(f"{blocked}/{len(worlds)} maps blocked during native generation")


if __name__ == "__main__":
    main()

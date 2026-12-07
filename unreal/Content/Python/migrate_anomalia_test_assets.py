"""Move existing test assets with Unreal's asset tools.

Run in the Unreal Editor with the Python Editor Script Plugin enabled.
Set ANOMALIA_APPLY_TEST_ASSET_MIGRATION=1 before launching the editor to apply.
Without it, the script reports the source and destination packages.
"""

import os

import unreal


MOVES = (
    ("/Game/Anomalia/CharacterTests", "/Game/Dev/Tests/Characters"),
    ("/Game/Anomalia/CompanionTests", "/Game/Dev/Tests/Companions"),
)


def live_assets(directory):
    registry = unreal.AssetRegistryHelpers.get_asset_registry()
    return [
        item for item in registry.get_assets_by_path(directory, recursive=True)
        if str(item.asset_class_path.asset_name) != "ObjectRedirector"
    ]


def migrate():
    if unreal.EditorLoadingAndSavingUtils.get_dirty_map_packages() or (
        unreal.EditorLoadingAndSavingUtils.get_dirty_content_packages()
    ):
        raise RuntimeError("Save the editor's open changes before migrating test assets.")

    assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
    moves = []
    for source, target in MOVES:
        items = live_assets(source)
        if not items:
            unreal.log(f"No test packages to move from {source}")
            continue
        if not assets.does_directory_exist(source):
            raise RuntimeError(f"Unreal could not locate {source}")
        for item in items:
            package = str(item.package_name)
            destination = target + package[len(source):]
            if assets.does_asset_exist(destination):
                raise RuntimeError(f"Destination already exists: {destination}")
        moves.append((source, target, len(items)))
        unreal.log(f"{len(items)} test packages: {source} -> {target}")

    if os.environ.get("ANOMALIA_APPLY_TEST_ASSET_MIGRATION") != "1":
        unreal.log("Preview only. Set ANOMALIA_APPLY_TEST_ASSET_MIGRATION=1 to apply.")
        return

    for source, target, count in moves:
        if not assets.rename_directory(source, target):
            raise RuntimeError(f"Unreal could not complete the move from {source}")
        if live_assets(source) or len(live_assets(target)) < count:
            raise RuntimeError(f"Verify the moved packages in {target}")
        unreal.log(f"Moved {count} test packages to {target}")


if __name__ == "__main__":
    migrate()

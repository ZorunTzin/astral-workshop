"""Explicit Loader 1.4 staging adjustments; never applied to 1.3 builds."""
from pathlib import Path
import hashlib
import json
import shutil

PLACEHOLDER_SHA256 = '3d7162ab1eb94547f821c3d73d5b1f4f52d5d6e1b556a2902699742a05b21ea9'
PLACEHOLDER_MODELS = ['vfx/meshes/fx_mesh_bonefrag01_lod0.model', 'vfx/meshes/fx_mesh_bonefrag02_lod0.model', 'vfx/meshes/fx_mesh_bonefrag03_lod0.model', 'vfx/meshes/fx_mesh_bonefrag04_lod0.model', 'vfx/meshes/character/enemy/sandmaggot1/fx_sandmaggot1_dirtpile_alphablend_lod0.model', 'vfx/meshes/character/enemy/sandmaggot1/fx_sandmaggot1_dirtpile_opaque_lod0.model', 'vfx/meshes/character/enemy/sandmaggot1/fx_sandmaggot1_stencil_lod0.model', 'vfx/meshes/lit_mesh/guts/guts01_lod0.model', 'vfx/meshes/lit_mesh/guts/guts02_lod0.model', 'vfx/meshes/lit_mesh/guts/guts03_lod0.model', 'vfx/meshes/lit_mesh/guts/guts04_lod0.model', 'vfx/meshes/lit_mesh/guts/guts05_lod0.model', 'vfx/meshes/lit_mesh/guts/guts06_lod0.model', 'vfx/meshes/lit_mesh/guts/guts07_lod0.model', 'vfx/meshes/lit_mesh/guts/guts08_lod0.model', 'vfx/meshes/lit_mesh/guts/guts09_lod0.model', 'vfx/meshes/missiles/corpse_explosion_gorepile/gore06_lod0.model', 'vfx/meshes/missiles/corpse_explosion_gorepile/gore06_lod1.model', 'vfx/meshes/missiles/corpse_explosion_gorepile/gore06_lod2.model', 'vfx/meshes/missiles/corpse_explosion_gorepile/gore06_lod3.model', 'vfx/meshes/missiles/corpse_explosion_gorepile/gore06_lod4.model', 'vfx/meshes/missiles/corpse_explosion_gorepile/vfx_mesh_corpse_explosion_gorepile_lod0.model', 'vfx/meshes/missiles/corpse_explosion_gorepile/vfx_mesh_corpse_explosion_gorepile_lod1.model', 'vfx/meshes/missiles/corpse_explosion_gorepile/vfx_mesh_corpse_explosion_gorepile_lod2.model', 'vfx/meshes/missiles/corpse_explosion_gorepile/vfx_mesh_corpse_explosion_gorepile_lod3.model', 'vfx/meshes/missiles/corpse_explosion_gorepile/vfx_mesh_corpse_explosion_gorepile_lod4.model']
MONSTER_HUD = """
[d2rcore.monster_hud]
enabled = true
show_life = true
show_level = true
show_auras = true
show_aura_levels = true
show_resistances = true
replace_immunity_text = false
"""

def migrate_hud_config(root):
    root = Path(root)
    config = root / 'd2rloader/config/d2rloader.toml'
    text = config.read_text(encoding='utf-8-sig') if config.exists() else ''
    if '[d2rcore.monster_hud]' not in text:
        config.parent.mkdir(parents=True, exist_ok=True)
        config.write_text(text.rstrip() + '\n' + MONSTER_HUD, encoding='utf-8')
    # Match the launcher's one-time migration while preserving unrelated settings.
    import re
    marker = '# astral-monster-hud-resistance-migration-1'
    text = config.read_text(encoding='utf-8-sig')
    if marker not in text:
        def repair(match):
            body = match[2]
            for key in ('enabled', 'show_resistances'):
                pattern = rf'(?m)^\s*{key}\s*=\s*(?:true|false)[^\r\n]*$'
                body = re.sub(pattern, key+' = true', body) if re.search(pattern, body) else body.rstrip()+'\n'+key+' = true\n'
            return match[1]+body.rstrip()+'\n'+marker+'\n\n'
        text = re.sub(r'(?ms)(^\s*\[d2rcore\.monster_hud\][^\r\n]*\r?\n)(.*?)(?=^\s*\[|\Z)', repair, text)
        config.write_text(text, encoding='utf8')

def prepare(root):
    root = Path(root)
    integration = Path(__file__).parent
    plugin = integration / 'upstream/mapsense-loader14/d2rl-ruffneckk-mapsense.dll'
    assert hashlib.sha256(plugin.read_bytes()).hexdigest() == '2715a07609f9d2df7fd5fc046569fe6f09cf1ee3c80b0c48a2c4a765ac5e6946'
    plugins = root / 'd2rloader/plugins'
    plugins.mkdir(parents=True, exist_ok=True)
    shutil.copy2(plugin, plugins / plugin.name)
    # Retired plugins are generated legacy inputs, replaced by Loader 1.4 services.
    for name in ('fmmp-auto-collectibles.dll', 'fmmp-monster-display.dll', 'fmmp-mercenary-charms.dll'):
        (plugins / name).unlink(missing_ok=True)
    menus = Path(__file__).parent / 'upstream/loader14-menus'
    for source in menus.rglob('*.json'):
        destination = root / 'data' / source.relative_to(menus)
        destination.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(source, destination)
    # Validate the entire exclusion list before modifying any asset.
    for relative in PLACEHOLDER_MODELS:
        path = root / 'data/hd' / relative
        if path.exists() and hashlib.sha256(path.read_bytes()).hexdigest() != PLACEHOLDER_SHA256:
            raise ValueError(f'Unexpected model content: {relative}')
    removed = []
    for relative in PLACEHOLDER_MODELS:
        path = root / 'data/hd' / relative
        if path.exists():
            if hashlib.sha256(path.read_bytes()).hexdigest() != PLACEHOLDER_SHA256:
                raise ValueError(f'Unexpected model content: {relative}')
            path.unlink()
            removed.append(relative)
    migrate_hud_config(root)
    for filename in ('pauselayouthd.json', 'pauselayoutgardenhd.json'):
        path = root / 'data/global/ui/layouts' / filename
        if not path.exists():
            continue
        layout = json.loads(path.read_text(encoding='utf-8-sig'))
        children = {node['name']: node for node in layout['children']}
        if all(name in children for name in ('PauseTable', 'PauseTableExtra', 'LootChron Separator')):
            table = children['PauseTable']
            # Native four-row menu plus the optional Workshop information row.
            offset = (len(table['children']) - 4) * table['fields']['rowHeight']
            children['PauseTableExtra']['fields']['rect']['y'] = 255 + offset
            children['LootChron Separator']['fields']['rect']['y'] = 229 + offset
            path.write_text(json.dumps(layout, indent=2) + '\n', encoding='utf-8')
    from integration.inventory_plugins import install as install_inventory_plugins
    install_inventory_plugins(root)
    return removed

if __name__ == '__main__':
    import sys
    print('Excluded legacy model overrides:', len(prepare(sys.argv[1])))

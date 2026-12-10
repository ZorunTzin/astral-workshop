# Workshop Inventory Deposit build

Clone the upstream commit in PROVENANCE.json and initialize its pinned SDK
submodule. Copy source-overlay over that checkout. In a VS x64 developer
prompt, run CMake 3.29+ on plugins/inventory-deposit using NMake Makefiles and
Release, build, then ctest --output-on-failure. Python 3.10+ and Pillow required.
The original upstream binary is preserved in sibling inventory-plugins.
See source-overlay/plugins/inventory-deposit/docs/WORKSHOP-COMPATIBILITY.md.

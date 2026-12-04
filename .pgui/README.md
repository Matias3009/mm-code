# .pgui -- files managed by project-gui

| Path | What | In git? |
|------|------|---------|
| `config.mk` | generated variables (from `../project.pgui`) | yes, so the project builds without project-gui |
| `rules.mk` | generated standard rules | yes |
| `debug/` | debugger settings (gdbinit, launch configs) for the debugger module | yes |
| `analysis/` | call-graph caches and exports | no |
| `profile/` | perf.data, folded stacks, flamegraph SVGs | no |

Do not edit `config.mk` or `rules.mk`: change the settings in project-gui, or
edit `../project.pgui` and run `project-gui regen .`. Overrides belong in the
main `Makefile`, between `include .pgui/config.mk` and `include .pgui/rules.mk`.

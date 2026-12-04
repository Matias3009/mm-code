# =============================================================================
#  mm-code  --  main Makefile
# =============================================================================
#  This file is YOURS: project-gui creates it once and never rewrites it.
#
#  project-gui writes the settings of project.pgui to .pgui/config.mk and
#  the standard rules to .pgui/rules.mk; this file includes both. So:
#
#    * change flags, libraries and directories in project-gui (or in
#      project.pgui followed by `project-gui regen .`), not in .pgui/*.mk
#    * override any variable in the block between the two includes:
#          CXXFLAGS += -DMY_FEATURE
#          RUN_ARGS := --verbose
#          RUN_CMD   = ./bin/mm-code < input.txt
#    * add your own targets at the end; a comment line of the form
#      "#  make <target>   description" is listed by `make help`
#
#  `make help` lists every target, generated and yours.
# =============================================================================

include .pgui/config.mk

# ---- overrides --------------------------------------------------------------

include .pgui/rules.mk

# ---- your targets -----------------------------------------------------------

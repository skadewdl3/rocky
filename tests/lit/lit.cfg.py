import os
import lit.formats

config.name = "rocky-lit"
config.test_format = lit.formats.ShTest(execute_external=False)
config.suffixes = [".rocky"]
config.test_source_root = os.path.dirname(__file__)
config.test_exec_root = config.test_source_root

# CMake supplies the paths for the compiler, sample and FileCheck.
pong = lit_config.params.get("pong", "pong-missing")
rocky = lit_config.params.get("rocky", "rocky-missing")
filecheck = lit_config.params.get("filecheck", "FileCheck")

config.substitutions.append(("%pong", pong))
config.substitutions.append(("%rocky", rocky))
config.substitutions.append(("FileCheck", filecheck))


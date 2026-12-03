"""Validate canonical minimal starter data against actual native World/DB serializers.

Writes generated C++/executables/logs/JSON only under Build/StarterProfile.
Does not alter canonical SQL/Run files and never starts game/SQL services.
"""
import importlib.util,pathlib
root=pathlib.Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('starter_profile_generator',root/'Tools/generate_starter_profile.py')
generator=importlib.util.module_from_spec(spec);spec.loader.exec_module(generator)
if __name__=='__main__':generator.run(False)

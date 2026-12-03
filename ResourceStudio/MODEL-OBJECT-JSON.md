# Object model JSON links

`model_object_json.py` reads `GameSource/resource/mdlObj.inc` and the compiled object IDs in `defineObj.h`. The owning loader in `GameSource/Program/_Common/ModelMng.cpp:479-638` parses the object names, indices, model types, parts, transforms and optional motions. `MakeModelName` at lines 87-143 constructs `obj_<name>.o3d` for mesh entries. The new read-only JSON records retain the category path, source field tokens, ID, source line, model type, optional motions, and matching asset hashes/locations. The full UTF-16LE source is also stored as a line envelope that reconstructs the original bytes exactly.

Current B238 result: **754** object records with no unresolved object IDs or duplicate object IDs. **718** mesh assets resolve to one content hash in the copied Client/Server binary manifest. **Two** mesh filenames are missing on both sides: `obj_MaEveHalloween.o3d` (object 614) and `obj_dunTest.o3d` (object 232). **34** `MODELTYPE_SFX` names follow a different loader path and remain unverified; they are not mislabeled as missing meshes. No same-name model resolves to different content hashes. This is filename/hash validation, not a rendering or collision check.

The source fields are named from the loader and source header. Values remain raw to preserve symbols and exact formatting; typed editing is not enabled. Any change requires a source/resource build and client/world validation. The JSON metadata does not replace `.o3d` or effect files.

Run from `ResourceStudio/`:

```powershell
python -m unittest -v test_model_object_json
python model_object_json.py
```

# UI alignment rollback

Owner reported missing login texts in b53eb64f and requested reverting the UI changes for now. All ten game services stopped gracefully; zero pending save journals. Restore WndControl.cpp and the three resdata.inc files byte-for-byte to the previously working 185cb8c3 revision. This removes the shared text fitting/wrapping, text draw/scroll changes, combo geometry and broad resource geometry changes, not the quest or gameplay functionality. The login symptom is consistent with a shared renderer regression; exact visual confirmation requires a client retest.

Retain the V15-style quest categories/list/details/tracking, available quests and eligibility, exact Penya/EXP and current-character level/PXP estimate, EXP Box success notification, original blinking blue dot, 60-unit spawn-centered leash, durable PK and pickup messages, and original collision source. The prior V15 detail size 272 x 416 is restored; longer content may need native scrolling. The broad alignment audit is deferred, not declared fixed. Future UI changes should be scoped to individual screens, with login/selection/character entry visual gates before integration.

Restored file hashes:
- Source/Program/_Interface/WndControl.cpp: dd6e9fa9065c899f0b04d632de78f7c0f87109aa4cecd894d72736b36b9ede33
- Client/resdata.inc: 07951a5fb7570125739e22c4a3f1f8978038f8ea8366a3153721253c99600554
- Server/Resource/resdata.inc: 56cb39a09a95835ab7893d85617585757a3f82b9e8db2189079b18bff9418f43
- Source/resource/resdata.inc: 07951a5fb7570125739e22c4a3f1f8978038f8ea8366a3153721253c99600554

#ifndef V5_PK_REVISION_CUTOVER_GATE_166_H
#define V5_PK_REVISION_CUTOVER_GATE_166_H
// Paired DB epoch persistence, ordinary-save cutover and world quiescence are
// not jointly activated. Explicitly fail closed in this isolated source.
inline bool PKRevisionCutover166Ready(){return false;}
#endif

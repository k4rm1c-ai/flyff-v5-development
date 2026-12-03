#ifndef V5_PK_GROUND_VISUAL_181_H
#define V5_PK_GROUND_VISUAL_181_H
namespace PkGroundVisual181 {
template<class HasModel>
inline unsigned long Choose(unsigned long actual,unsigned long fallback,
                            HasModel hasModel) {
    return hasModel(actual) ? actual : fallback;
}
}
#endif

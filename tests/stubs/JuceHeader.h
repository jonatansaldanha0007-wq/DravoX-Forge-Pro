#pragma once
#include <algorithm>
namespace juce {
template<class T> T jmax(T a,T b){return std::max(a,b);}
template<class T> T jmin(T a,T b){return std::min(a,b);}
template<class T> T jlimit(T lo,T hi,T v){return std::clamp(v,lo,hi);}
}

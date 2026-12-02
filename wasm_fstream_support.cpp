// Web build helper only (not part of the FoodHub program).
// The WebAssembly C++ library ships without file-stream code, so we
// create it here so that ifstream/ofstream in FoodHub.cpp work in the browser.
#include <fstream>
template class std::basic_filebuf<char>;
template class std::basic_ifstream<char>;
template class std::basic_ofstream<char>;

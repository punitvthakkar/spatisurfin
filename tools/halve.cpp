#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>

struct Layout {
  size_t headerWords, widthWord, mipWord, layers, blockBytes;
};

static bool layoutOf(const std::vector<uint32_t>& head, Layout& out) {
  const uint32_t textureArray = 0x58545053, ortho = 0x4F525448;
  if (head[0] == textureArray) out = {6, 2, 4, head[1], 8};
  else if (head[0] == ortho) out = {8, 1, 3, 1, 8};
  else return false;
  return true;
}

int main(int argc, char** argv) {
  if (argc != 3) return 1;
  std::ifstream in(argv[1], std::ios::binary);
  std::vector<char> bytes{std::istreambuf_iterator<char>(in), {}};
  if (bytes.size() < 32) return 2;

  std::vector<uint32_t> head(8);
  std::copy_n(bytes.data(), 32, reinterpret_cast<char*>(head.data()));
  Layout l;
  if (!layoutOf(head, l)) return 3;

  uint32_t &width = head[l.widthWord], &height = head[l.widthWord + 1];
  const size_t skip = size_t(width / 4) * (height / 4) * l.blockBytes * l.layers;
  const size_t start = l.headerWords * 4 + skip;
  if (start >= bytes.size()) return 4;
  width /= 2;
  height /= 2;
  head[l.mipWord]--;

  std::ofstream out(argv[2], std::ios::binary);
  out.write(reinterpret_cast<char*>(head.data()), l.headerWords * 4);
  out.write(bytes.data() + start, bytes.size() - start);
  return out ? 0 : 5;
}

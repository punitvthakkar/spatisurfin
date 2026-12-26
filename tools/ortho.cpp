#define main etc2_main
#include "etc2.cpp"
#undef main

int main(int argc, char** argv) {
  if (argc != 5) return 1;
  const int size = atoi(argv[2]);
  Img level;
  level.mk(size, size);
  FILE* raw = fopen(argv[1], "rb");
  if (!raw || fread(level.p.data(), 1, level.p.size(), raw) != level.p.size()) return 2;
  fclose(raw);

  float bounds[4];
  FILE* map = fopen(argv[3], "rb");
  if (!map || fseek(map, 28, SEEK_SET) || fread(bounds, 4, 4, map) != 4) return 3;
  fclose(map);

  std::vector<Img> mips{level};
  while (mips.back().w > 4) mips.push_back(half(mips.back()));
  std::vector<std::vector<uint8_t>> packed(mips.size());
  std::vector<std::thread> workers;
  for (size_t i = 0; i < mips.size(); i++) workers.emplace_back([&, i] { packed[i] = encImg(mips[i]); });
  for (auto& w : workers) w.join();

  const uint32_t header[4] = {0x4F525448, uint32_t(size), uint32_t(size), uint32_t(mips.size())};
  FILE* out = fopen(argv[4], "wb");
  if (!out) return 4;
  fwrite(header, 4, 4, out);
  fwrite(bounds, 4, 4, out);
  for (auto& p : packed) fwrite(p.data(), 1, p.size(), out);
  fclose(out);
  printf("%s: %zu levels, %.0f x %.0f m\n", argv[4], mips.size(), bounds[2] - bounds[0], bounds[3] - bounds[1]);
  return 0;
}

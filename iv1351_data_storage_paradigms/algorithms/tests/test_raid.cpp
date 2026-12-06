#include "../raid.cpp"

#include "testing.cpp"

#include <cstddef>
#include <vector>

using namespace dbbook::raid;

int main() {
  // --- Section 16.10 (p. 584): data striping --------------------------------
  // Block-level: block j -> disk (j mod m). Book figure, m = 4.
  CHECK_EQ(Striping::blockToDisk(0, 4), std::size_t{0});
  CHECK_EQ(Striping::blockToDisk(5, 4), std::size_t{1});
  CHECK_EQ(Striping::blockToDisk(7, 4), std::size_t{3});
  // Bit-level: bit n -> disk (n mod 4) (p. 586): bits 0,4 -> disk 0; 1,5 -> 1.
  CHECK_EQ(Striping::bitToDisk(0, 4), std::size_t{0});
  CHECK_EQ(Striping::bitToDisk(4, 4), std::size_t{0});
  CHECK_EQ(Striping::bitToDisk(5, 4), std::size_t{1});

  // --- Section 16.10.1 (p. 585): mirroring (RAID 1) -------------------------
  Mirror mirror(4);
  mirror.write(0, 111);
  mirror.write(1, 222);
  CHECK(mirror.consistent());
  CHECK_EQ(mirror.readFromA(0), 111);
  CHECK_EQ(mirror.readFromB(0), 111);
  // If one disk fails, recover the block from the surviving mirror.
  CHECK_EQ(mirror.recoverFromB(1), 222);

  // --- Section 16.10.3 (p. 587): parity reconstruction (RAID 4/5) -----------
  // Stripe of three data blocks; parity = XOR of the data.
  std::vector<int> data = {0b1011, 0b0110, 0b1100};
  const int p = ParityArray::parity(data);  // 1011 ^ 0110 ^ 1100 = 0001
  CHECK_EQ(p, 0b0001);

  // Lose data block 1 (value 0b0110). Reconstruct from the survivors: the two
  // remaining data blocks plus the parity block.
  std::vector<int> survivors = {data[0], data[2], p};
  CHECK_EQ(ParityArray::reconstructLostBlock(survivors), 0b0110);

  // Losing the parity disk: recompute it from the data blocks.
  std::vector<int> data_only = {data[0], data[1], data[2]};
  CHECK_EQ(ParityArray::reconstructLostBlock(data_only), p);

  // RAID 4: single dedicated parity disk at index m-1.
  CHECK_EQ(ParityArray::raid4ParityDisk(4), std::size_t{3});

  // RAID 5 distributes parity (Figure 16.14): stripe 0 -> disk 3, stripe 1 ->
  // disk 2, stripe 2 -> disk 1, stripe 3 -> disk 0.
  CHECK_EQ(ParityArray::raid5ParityDisk(0, 4), std::size_t{3});
  CHECK_EQ(ParityArray::raid5ParityDisk(1, 4), std::size_t{2});
  CHECK_EQ(ParityArray::raid5ParityDisk(2, 4), std::size_t{1});
  CHECK_EQ(ParityArray::raid5ParityDisk(3, 4), std::size_t{0});

  // --- Section 16.10.1 (p. 585): reliability arithmetic ---------------------
  // Array MTBF = MTBF / n. 200,000 h over 100 disks = 2,000 h.
  CHECK_NEAR(Reliability::arrayMtbfHours(200000.0, 100), 2000.0, 1e-6);
  // Seagate 10K: 1,400,000 h over 1,000 disks = 1,400 h.
  CHECK_NEAR(Reliability::arrayMtbfHours(1400000.0, 1000), 1400.0, 1e-6);

  // Mirrored mean time to data loss: (200,000)^2 / (2 * 24) = 8.33e8 hours.
  CHECK_NEAR(Reliability::meanTimeToDataLossMirroredHours(200000.0, 24.0),
             8.3333e8, 1e5);

  return testing::summary("raid");
}

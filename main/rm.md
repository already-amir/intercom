cmake -S . -B build/simulation \
    -DPLATFORM=simulation \
    -DCMAKE_BUILD_TYPE=Debug


cmake --build build/simulation -j4


./build/simulation/intercom_sim



.PHONY: release debug clean

BUILD_DIR ?= build

release:
	cmake -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=Release .
	cmake --build $(BUILD_DIR) -j$$(nproc)

debug:
	cmake -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=Debug .
	cmake --build $(BUILD_DIR) -j$$(nproc)

clean:
	rm -rf $(BUILD_DIR)
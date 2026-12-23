rebuild:
	rm -rf build && cmake -S . -B build && cmake --build build

run:
	open -n build/lab2.app

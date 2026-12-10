mac-build:
	./scripts/mac-build.sh
	python3 ./scripts/package.py foo_nowbar.fb2k-component --mac build-mac/foo_nowbar.component

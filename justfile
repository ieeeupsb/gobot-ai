_default:
    @just -l

[group: 'dev']
_config mode='Release':
    @cmake -B build -DCMAKE_BUILD_TYPE={{mode}}

# Compile the project. Release mode or Debug mode
[group: 'dev']
compile mode='Release': (_config mode)
    @echo "Compiling the project..."
    @cmake --build build --parallel

# Exec the project without recompiling
[group: 'dev']
exec:
    @./build/gobot

# Compile and Exec the project
[group: 'dev']
run: compile exec

# Delete the build/ folder
[group: 'dev']
clean:
    @echo "Removing compilation files..."
    @rm -rf build/

# Run all tests
[group: 'dev']
[group: 'test']
tests: (compile 'Debug')
    @ctest --test-dir build --output-on-failure

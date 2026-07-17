# Build instructions

```bash
cmake -Bbuild -G<generator>
cmake --build build --target tide-delay-plugin --parallel --config <Debug|Release>
cp -r build/<Debug|Release>/tide-delay-plugin.clap path/to/plugin/folder
./remake.sh
```
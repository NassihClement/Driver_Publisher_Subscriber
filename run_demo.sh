echo "Building project..."
make clean
make
if [ $? -eq 0 ]; then
    echo "Build successful! Running..."
    ./main
else
    echo "Build failed!"
    exit 1
fi
make clean

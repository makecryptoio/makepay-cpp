# Setup

## CMake

```cmake
add_subdirectory(makepay-cpp)
target_link_libraries(your_app PRIVATE MakePay::makepay)
```

Provide an HTTP transport for your environment:

```cpp
makepay::HttpResponse transport(const makepay::HttpRequest& request);
```

Use server-side code for payment creation. Do not place MakePay merchant
secrets in shipped clients.


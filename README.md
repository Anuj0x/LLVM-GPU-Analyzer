# CUDAAdvisor v2.0

A modern, high-performance LLVM-based runtime profiling and instrumentation framework for CUDA applications. This project provides comprehensive analysis capabilities for memory access patterns, call path tracking, and performance optimization of GPU kernels through advanced LLVM instrumentation.

## 🚀 Key Features

- **Modern C++17/20 Architecture**: Built with contemporary C++ standards and LLVM APIs for optimal performance
- **Unified Instrumentation Engine**: Single-pass framework consolidating multiple analysis types
- **Fine-Grained Control**: Configurable instrumentation with runtime profiling options
- **Cross-Platform Support**: Native Windows, Linux, and macOS compatibility
- **Extensible Plugin System**: Modular design for custom analysis and instrumentation
- **Production-Ready Build**: Modern CMake with comprehensive package management and CI/CD support

## 📋 Table of Contents

- [Requirements](#-requirements)
- [Installation](#-installation)
- [Quick Start](#-quick-start)
- [Configuration](#-configuration)
- [API Reference](#-api-reference)
- [Examples](#-examples)
- [Testing](#-testing)
- [Contributing](#-contributing)
- [License](#-license)
- [Creator](#-creator)

## 🔧 Requirements

### System Requirements
- **OS**: Windows 10+, Ubuntu 18.04+, macOS 10.15+
- **Compiler**: GCC 9+, Clang 10+, MSVC 2019+
- **Build System**: CMake 3.20+
- **RAM**: 4GB minimum, 8GB recommended for large codebases

### Core Dependencies
- **LLVM**: 15.0+ (required for instrumentation)
- **CUDA Toolkit**: 7.0+ (optional, enables CUDA-specific features)
- **Documentation**: Doxygen (optional, for API docs)

### LLVM Installation

#### Ubuntu/Debian
```bash
wget -O - https://apt.llvm.org/llvm.sh | sudo bash -s -- 15
sudo apt-get install llvm-15-dev clang-15 libclang-15-dev
```

#### macOS (Homebrew)
```bash
brew install llvm@15
```

#### Windows
Download pre-built LLVM from [releases.llvm.org](https://releases.llvm.org/).

## 📦 Installation

### Build from Source

1. **Get the source**
   ```bash
   git clone https://github.com/Anuj0x/cuda-advisor.git
   cd cuda-advisor
   ```

2. **Configure build**
   ```bash
   mkdir build && cd build
   cmake .. -DCMAKE_BUILD_TYPE=Release
   ```

   **Build Options:**
   - `-DCUDA_ADVISOR_BUILD_SHARED=ON/OFF`: Shared library
   - `-DCUDA_ADVISOR_BUILD_STATIC=ON/OFF`: Static library
   - `-DCUDA_ADVISOR_BUILD_TESTS=ON/OFF`: Test suite
   - `-DCUDA_ADVISOR_ENABLE_DEBUG=ON/OFF`: Debug logging
   - `-DCMAKE_INSTALL_PREFIX=/custom/path`: Install location

3. **Compile and install**
   ```bash
   make -j$(nproc)
   sudo make install
   ```

### Package Manager Installation

#### vcpkg
```bash
vcpkg install cuda-advisor
```

#### Conan
```bash
conan install cuda-advisor/2.0.0@
```

## 🚀 Quick Start

### Basic Usage

1. **Include headers**
   ```cpp
   #include <CUDAAdvisor.h>
   ```

2. **Configure and initialize**
   ```cpp
   cuda_advisor::AdvisorConfig config;
   config.enableMemoryTracing = true;
   config.enableCallPathTracking = true;
   config.bufferSize = 32 * 1024 * 1024; // 32MB

   cuda_advisor::CUDAAdvisor advisor(config);
   ```

3. **Apply instrumentation**
   ```bash
   # LLVM pass plugin mode
   opt -load-pass-plugin=libcuda_advisor.so -passes="cuda-advisor" input.bc -o output.bc

   # Legacy pass manager
   opt -load=libcuda_advisor.so -cuda-advisor input.bc -o output.bc
   ```

### Command Line Integration

```bash
# Standard instrumentation
opt -load-pass-plugin=libcudaa_advisor.so \
    -passes="cuda-advisor" \
    input.ll -o output.ll

# Advanced configuration
opt -load-pass-plugin=libcudaa_advisor.so \
    -passes="cuda-advisor<memory-tracing=1;call-tracking=1;buffer-size=33554432>" \
    input.ll -o output.ll
```

## ⚙️ Configuration

### AdvisorConfig Structure

```cpp
struct AdvisorConfig {
    bool enableMemoryTracing = true;     // Memory access profiling
    bool enableCallPathTracking = true;  // Function call analysis
    bool enableBranchInstrumentation = true;  // Control flow tracking
    bool enableTimeMeasurement = false;  // Performance timing
    size_t bufferSize = 24 * 1024 * 1024; // 24MB trace buffer
    std::string outputPrefix = "cuda_advisor"; // Output naming
};
```

### Runtime Configuration

**Environment Variables:**
- `CUDA_ADVISOR_DEBUG=1`: Enable verbose logging
- `CUDA_ADVISOR_BUFFER_SIZE=67108864`: Custom buffer size (64MB)
- `CUDA_ADVISOR_OUTPUT_DIR=/path/to/output`: Output directory

## 📖 API Reference

### Primary Classes

#### CUDAAdvisor
Core instrumentation orchestrator with unified analysis pipeline.

```cpp
class CUDAAdvisor {
public:
    explicit CUDAAdvisor(AdvisorConfig config = AdvisorConfig());
    ~CUDAAdvisor();

    // Main instrumentation pipeline
    llvm::PreservedAnalyses run(llvm::Module& module,
                               llvm::ModuleAnalysisManager& mam);

    // Runtime configuration
    void setConfig(const AdvisorConfig& config);
    const AdvisorConfig& getConfig() const;

    // Analysis results access
    const std::vector<KernelInfo>& getKernels() const;
    std::vector<MemoryAccess> getMemoryAccesses(const std::string& kernelName) const;
};
```

#### KernelInfo
CUDA kernel metadata and analysis results.

```cpp
struct KernelInfo {
    std::string name;
    std::string mangledName;
    llvm::Function* function = nullptr;
    std::vector<llvm::Type*> argTypes;
    bool isKernel = false;
};
```

#### MemoryAccess
Detailed memory access pattern information.

```cpp
struct MemoryAccess {
    llvm::Instruction* instruction = nullptr;
    llvm::Value* address = nullptr;
    uint64_t size = 0;
    bool isLoad = false;
    bool isStore = false;
    std::pair<unsigned, unsigned> location; // source location
};
```

## 💡 Usage Examples

### CUDA Kernel Analysis

```cpp
#include <CUDAAdvisor.h>

__global__ void matrixMultiply(float* A, float* B, float* C, int N) {
    int row = blockIdx.y * blockDim.y + threadIdx.y;
    int col = blockIdx.x * blockDim.x + threadIdx.x;

    if (row < N && col < N) {
        float sum = 0.0f;
        for (int k = 0; k < N; ++k) {
            sum += A[row * N + k] * B[k * N + col];
        }
        C[row * N + col] = sum;
    }
}

int main() {
    // CUDAAdvisor automatically instruments memory accesses and call patterns
    matrixMultiply<<<grid, block>>>(d_A, d_B, d_C, N);
    return 0;
}
```

### Advanced Configuration

```cpp
#include <CUDAAdvisor.h>

int main() {
    cuda_advisor::AdvisorConfig config;

    // Selective instrumentation
    config.enableMemoryTracing = true;
    config.enableCallPathTracking = false;  // Skip call tracking
    config.enableBranchInstrumentation = true;
    config.bufferSize = 128 * 1024 * 1024;  // 128MB buffer
    config.outputPrefix = "gpu_profile_analysis";

    cuda_advisor::CUDAAdvisor advisor(config);

    // Apply to LLVM module...
    return 0;
}
```

### Build System Integration

#### CMake Integration
```cmake
find_package(cuda_advisor REQUIRED)

add_executable(gpu_application main.cu)
target_link_libraries(gpu_application cuda_advisor::cuda_advisor)
```

#### Makefile Setup
```makefile
CXXFLAGS += $(shell pkg-config --cflags cuda_advisor)
LDFLAGS += $(shell pkg-config --libs cuda_advisor)

gpu_app: main.cu
    $(NVCC) $(CXXFLAGS) $< -o $@ $(LDFLAGS)
```

## 🧪 Testing & Validation

### Build Test Suite
```bash
cd build
cmake .. -DCUDA_ADVISOR_BUILD_TESTS=ON
make -j$(nproc)
```

### Run Tests
```bash
# Execute all tests
ctest

# Specific test execution
ctest -R memory_instrumentation

# Detailed output
ctest -V --output-on-failure
```

### Performance Benchmarking
```bash
# Run performance benchmarks
make benchmark
./tests/cuda_advisor_benchmark
```

## 🤝 Contributing

Contributions welcome! See [CONTRIBUTING.md](CONTRIBUTING.md) for guidelines.

### Development Workflow

1. **Clone and setup**
   ```bash
   git clone https://github.com/Anuj0x/cuda-advisor.git
   cd cuda-advisor
   ```

2. **Create feature branch**
   ```bash
   git checkout -b feature/enhancement-name
   ```

3. **Development build**
   ```bash
   mkdir build && cd build
   cmake .. -DCMAKE_BUILD_TYPE=Debug -DCUDA_ADVISOR_ENABLE_DEBUG=ON
   make -j$(nproc)
   ```

4. **Validate changes**
   ```bash
   make test
   ```

### Development Standards

- Modern C++17/20 idioms and patterns
- LLVM coding conventions compliance
- Comprehensive unit test coverage
- Documentation for public APIs
- Cross-platform compatibility

## 📄 License

Licensed under Apache License 2.0. See [LICENSE](LICENSE) file for details.

## 👨‍💻 Creator

**Anuj0x** - https://github.com/Anuj0x

Expert in advanced AI/ML technologies with extensive experience in:
- Programming & Scripting Languages
- Deep Learning & State-of-the-Art AI Models
- Generative Models & Autoencoders
- Advanced Attention Mechanisms & Model Optimization
- Multimodal Fusion & Cross-Attention Architectures
- Reinforcement Learning & Neural Architecture Search
- AI Hardware Acceleration & MLOps
- Computer Vision & Image Processing
- Data Management & Vector Databases
- Agentic LLMs & Prompt Engineering
- Forecasting & Time Series Models
- Optimization & Algorithmic Techniques
- Blockchain & Decentralized Applications
- DevOps, Cloud & Cybersecurity
- Quantum AI & Circuit Design
- Web Development Frameworks

---

**CUDAAdvisor v2.0** - Advanced GPU profiling for next-generation CUDA applications.

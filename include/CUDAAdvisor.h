#pragma once

#include <llvm/IR/Module.h>
#include <llvm/IR/PassManager.h>
#include <llvm/Passes/PassBuilder.h>
#include <llvm/Passes/PassPlugin.h>
#include <llvm/Support/raw_ostream.h>

#include <memory>
#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>

namespace cuda_advisor {

// Forward declarations
class InstrumentationContext;
class KernelInfo;
class MemoryAccessAnalyzer;
class CallPathTracker;

// Modern configuration structure
struct AdvisorConfig {
    bool enableMemoryTracing = true;
    bool enableCallPathTracking = true;
    bool enableBranchInstrumentation = true;
    bool enableTimeMeasurement = false;
    size_t bufferSize = 24 << 20; // 24MB default
    std::string outputPrefix = "cuda_advisor";
};

// Kernel metadata
struct KernelInfo {
    std::string name;
    std::string mangledName;
    llvm::Function* function = nullptr;
    std::vector<llvm::Type*> argTypes;
    bool isKernel = false;

    KernelInfo() = default;
    explicit KernelInfo(llvm::Function* f);
};

// Memory access information
struct MemoryAccess {
    llvm::Instruction* instruction = nullptr;
    llvm::Value* address = nullptr;
    uint64_t size = 0;
    bool isLoad = false;
    bool isStore = false;
    std::pair<unsigned, unsigned> location; // line, column

    MemoryAccess() = default;
    MemoryAccess(llvm::Instruction* inst, llvm::Value* addr, uint64_t sz,
                bool load, bool store, std::pair<unsigned, unsigned> loc);
};

// Main advisor class
class CUDAAdvisor {
private:
    AdvisorConfig config_;
    std::unique_ptr<InstrumentationContext> context_;
    std::vector<KernelInfo> kernels_;
    std::unordered_map<std::string, MemoryAccessAnalyzer*> analyzers_;

public:
    explicit CUDAAdvisor(AdvisorConfig config = AdvisorConfig());
    ~CUDAAdvisor();

    // Main instrumentation interface
    llvm::PreservedAnalyses run(llvm::Module& module,
                               llvm::ModuleAnalysisManager& mam);

    // Configuration
    void setConfig(const AdvisorConfig& config) { config_ = config; }
    const AdvisorConfig& getConfig() const { return config_; }

    // Analysis results
    const std::vector<KernelInfo>& getKernels() const { return kernels_; }
    std::vector<MemoryAccess> getMemoryAccesses(const std::string& kernelName) const;

private:
    // Internal implementation
    void discoverKernels(llvm::Module& module);
    void setupInstrumentation(llvm::Module& module);
    void instrumentHostCode(llvm::Module& module);
    void instrumentDeviceCode(llvm::Module& module);
    void finalizeInstrumentation(llvm::Module& module);

    // Helper methods
    bool isAnalysisFunction(const std::string& name) const;
    llvm::Function* createInstrumentationFunction(llvm::Module& module,
                                                const std::string& name,
                                                llvm::FunctionType* type);
    void insertCallInstrumentation(llvm::Module& module,
                                 llvm::CallInst* call,
                                 const std::string& caller,
                                 const std::string& callee);
};

// Modern LLVM pass implementation
class CUDAAdvisorPass : public llvm::PassInfoMixin<CUDAAdvisorPass> {
private:
    AdvisorConfig config_;

public:
    explicit CUDAAdvisorPass(AdvisorConfig config = AdvisorConfig())
        : config_(config) {}

    llvm::PreservedAnalyses run(llvm::Module& module,
                               llvm::ModuleAnalysisManager& mam);

    static bool isRequired() { return true; }
};

// Plugin entry point for modern LLVM
extern "C" LLVM_ATTRIBUTE_WEAK
llvm::PassPluginLibraryInfo llvmGetPassPluginInfo() {
    return {
        LLVM_PLUGIN_API_VERSION, "CUDAAdvisor", LLVM_VERSION_STRING,
        [](llvm::PassBuilder& pb) {
            pb.registerPipelineParsingCallback(
                [](llvm::StringRef name, llvm::ModulePassManager& mpm,
                   llvm::ArrayRef<llvm::PassBuilder::PipelineElement>) {
                    if (name == "cuda-advisor") {
                        mpm.addPass(CUDAAdvisorPass());
                        return true;
                    }
                    return false;
                });
        }
    };
}

} // namespace cuda_advisor

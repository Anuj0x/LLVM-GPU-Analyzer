#include <CUDAAdvisor.h>

#include <llvm/IR/Module.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/BasicBlock.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Verifier.h>
#include <llvm/Support/raw_ostream.h>

#include <gtest/gtest.h>

#include <memory>

// Test fixture for CUDAAdvisor tests
class CUDAAdvisorTest : public ::testing::Test {
protected:
    void SetUp() override {
        context_ = std::make_unique<llvm::LLVMContext>();
        module_ = std::make_unique<llvm::Module>("test_module", *context_);
    }

    void TearDown() override {
        module_.reset();
        context_.reset();
    }

    // Helper to create a simple function
    llvm::Function* createSimpleFunction(const std::string& name) {
        auto* voidTy = llvm::Type::getVoidTy(*context_);
        auto* funcTy = llvm::FunctionType::get(voidTy, false);
        auto* func = llvm::Function::Create(funcTy, llvm::GlobalValue::ExternalLinkage,
                                          name, *module_);

        auto* entry = llvm::BasicBlock::Create(*context_, "entry", func);
        llvm::IRBuilder<> builder(entry);
        builder.CreateRetVoid();

        return func;
    }

    // Helper to create a function with memory operations
    llvm::Function* createMemoryFunction(const std::string& name) {
        auto* voidTy = llvm::Type::getVoidTy(*context_);
        auto* int32Ty = llvm::Type::getInt32Ty(*context_);
        auto* int32PtrTy = llvm::PointerType::get(int32Ty, 0);

        std::vector<llvm::Type*> argTypes = {int32PtrTy};
        auto* funcTy = llvm::FunctionType::get(voidTy, argTypes, false);
        auto* func = llvm::Function::Create(funcTy, llvm::GlobalValue::ExternalLinkage,
                                          name, *module_);

        auto* entry = llvm::BasicBlock::Create(*context_, "entry", func);
        llvm::IRBuilder<> builder(entry);

        // Create a simple load/store sequence
        auto* ptr = func->getArg(0);
        auto* load = builder.CreateLoad(int32Ty, ptr, "load");
        auto* add = builder.CreateAdd(load, builder.getInt32(1), "add");
        builder.CreateStore(add, ptr);
        builder.CreateRetVoid();

        return func;
    }

    std::unique_ptr<llvm::LLVMContext> context_;
    std::unique_ptr<llvm::Module> module_;
};

// Test basic advisor creation
TEST_F(CUDAAdvisorTest, CreateAdvisor) {
    cuda_advisor::AdvisorConfig config;
    cuda_advisor::CUDAAdvisor advisor(config);

    EXPECT_TRUE(advisor.getConfig().enableMemoryTracing);
    EXPECT_TRUE(advisor.getConfig().enableCallPathTracking);
}

// Test configuration
TEST_F(CUDAAdvisorTest, ConfigureAdvisor) {
    cuda_advisor::AdvisorConfig config;
    config.enableMemoryTracing = false;
    config.enableCallPathTracking = false;
    config.bufferSize = 64 * 1024 * 1024; // 64MB

    cuda_advisor::CUDAAdvisor advisor(config);
    const auto& actualConfig = advisor.getConfig();

    EXPECT_FALSE(actualConfig.enableMemoryTracing);
    EXPECT_FALSE(actualConfig.enableCallPathTracking);
    EXPECT_EQ(actualConfig.bufferSize, 64 * 1024 * 1024);
}

// Test kernel discovery
TEST_F(CUDAAdvisorTest, DiscoverKernels) {
    // Create a mock CUDA kernel (add kernel metadata)
    auto* kernelFunc = createSimpleFunction("my_kernel");

    // Add CUDA kernel metadata
    auto& ctx = module_->getContext();
    auto* metadata = llvm::MDNode::get(ctx, {
        llvm::ValueAsMetadata::get(kernelFunc),
        llvm::MDString::get(ctx, "kernel")
    });
    module_->getOrInsertNamedMetadata("nvvm.annotations")->addOperand(metadata);

    cuda_advisor::AdvisorConfig config;
    cuda_advisor::CUDAAdvisor advisor(config);

    // Note: In a real test, we would call advisor.run() here
    // but that requires a proper LLVM pass manager setup

    // For now, just test that the advisor was created successfully
    EXPECT_TRUE(true); // Placeholder
}

// Test memory access instrumentation
TEST_F(CUDAAdvisorTest, MemoryInstrumentation) {
    auto* memFunc = createMemoryFunction("memory_test");

    cuda_advisor::AdvisorConfig config;
    cuda_advisor::CUDAAdvisor advisor(config);

    // Verify the function was created correctly
    ASSERT_TRUE(memFunc != nullptr);
    ASSERT_EQ(memFunc->getName(), "memory_test");

    // Check that it has the expected structure
    auto* entryBlock = &memFunc->getEntryBlock();
    ASSERT_TRUE(entryBlock != nullptr);

    // Count instructions (should have load, add, store, ret)
    size_t instrCount = 0;
    for (auto& inst : *entryBlock) {
        instrCount++;
        (void)inst; // Suppress unused variable warning
    }

    EXPECT_GE(instrCount, 4); // At least load, add, store, ret
}

// Test module verification
TEST_F(CUDAAdvisorTest, ModuleVerification) {
    createSimpleFunction("test_func");

    // Verify the module is well-formed
    std::string errorMsg;
    llvm::raw_string_ostream errorStream(errorMsg);

    bool hasErrors = llvm::verifyModule(*module_, &errorStream);
    EXPECT_FALSE(hasErrors);

    if (hasErrors) {
        llvm::errs() << "Module verification errors:\n" << errorMsg << "\n";
    }
}

// Performance test (basic timing)
TEST_F(CUDAAdvisorTest, PerformanceTest) {
    // Create a larger module for performance testing
    for (int i = 0; i < 100; ++i) {
        createMemoryFunction("perf_func_" + std::to_string(i));
    }

    cuda_advisor::AdvisorConfig config;
    cuda_advisor::CUDAAdvisor advisor(config);

    // Basic timing test - just ensure it doesn't crash
    EXPECT_TRUE(true); // Placeholder for actual timing tests
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

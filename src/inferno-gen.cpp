#include "mlir/IR/Builders.h"
#include "mlir/IR/MLIRContext.h"
#include "mlir/IR/BuiltinOps.h"
#include "mlir/IR/BuiltinTypes.h"
#include "mlir/Dialect/Affine/IR/AffineOps.h"
#include "mlir/Dialect/Func/IR/FuncOps.h"
#include "mlir/Dialect/Arith/IR/Arith.h"
#include "mlir/Dialect/MemRef/IR/MemRef.h"
#include "llvm/Config/llvm-config.h"

using namespace mlir;

void buildMatMul(OpBuilder &builder) {
    auto f32Type = builder.getF32Type();
    auto memrefType = MemRefType::get({1024, 1024}, f32Type);
    auto funcType = builder.getFunctionType({memrefType, memrefType, memrefType}, {});

    auto func = builder.create<func::FuncOp>(builder.getUnknownLoc(), "matmul", funcType);
    
    Block *entryBlock = func.addEntryBlock();
    builder.setInsertionPointToStart(entryBlock);

    Value A = entryBlock->getArgument(0);
    Value B = entryBlock->getArgument(1);
    Value C = entryBlock->getArgument(2);

    
    // Loop %i
    builder.create<affine::AffineForOp>(builder.getUnknownLoc(), 0, 1024, 1, ValueRange{}, [&](OpBuilder &b, Location loc, Value i, ValueRange args) {
        // Loop %j
        b.create<affine::AffineForOp>(loc, 0, 1024, 1, ValueRange{}, [&](OpBuilder &b, Location loc, Value j, ValueRange args) {
            // Loop %k
            b.create<affine::AffineForOp>(loc, 0, 1024, 1, ValueRange{}, [&](OpBuilder &b, Location loc, Value k, ValueRange args) {
                
                
                // Load A[i, k]
                Value a_val = b.create<affine::AffineLoadOp>(loc, A, ValueRange{i, k});
                
                // Load B[k, j]
                Value b_val = b.create<affine::AffineLoadOp>(loc, B, ValueRange{k, j});
                
                // Load C[i, j] (Accumulator)
                Value c_val = b.create<affine::AffineLoadOp>(loc, C, ValueRange{i, j});
                
                // Compute: prod = A * B
                Value prod = b.create<arith::MulFOp>(loc, a_val, b_val);
                
                // Compute: sum = C + prod
                Value sum = b.create<arith::AddFOp>(loc, c_val, prod);
                
                // Store C[i, j]
                b.create<affine::AffineStoreOp>(loc, sum, C, ValueRange{i, j});
                
                // Yield (continue loop)
                b.create<affine::AffineYieldOp>(loc);
            });
            b.create<affine::AffineYieldOp>(loc);
        });
        b.create<affine::AffineYieldOp>(loc);
    });

    builder.create<func::ReturnOp>(builder.getUnknownLoc());
}

int main() {
    MLIRContext context;

    context.getOrLoadDialect<affine::AffineDialect>();
    context.getOrLoadDialect<func::FuncDialect>();
    context.getOrLoadDialect<memref::MemRefDialect>();
    context.getOrLoadDialect<arith::ArithDialect>();

    OpBuilder builder(&context);
    
    ModuleOp module = ModuleOp::create(builder.getUnknownLoc());
    module->setAttr("llvm.target_triple",
                    builder.getStringAttr(LLVM_HOST_TRIPLE));
    builder.setInsertionPointToEnd(module.getBody());

    buildMatMul(builder);

    module.print(llvm::outs());
    return 0;
}
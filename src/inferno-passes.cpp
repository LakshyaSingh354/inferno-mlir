#include "../include/inferno-passes.h"

namespace {

struct InfernoTilingPass : public PassWrapper<InfernoTilingPass, OperationPass<func::FuncOp>> {
    MLIR_DEFINE_EXPLICIT_INTERNAL_INLINE_TYPE_ID(InfernoTilingPass)

    InfernoTilingPass() = default;
    InfernoTilingPass(const InfernoTilingPass &pass) : PassWrapper(pass) {}
    
    // CLI definition
    Option<unsigned> tileSize{*this, "tile-size",
                              llvm::cl::desc("Tile size for the loops"),
                              llvm::cl::init(32)};

    StringRef getArgument() const override { return "inferno-tile"; }
    StringRef getDescription() const override { return "Tiles affine loops for cache locality"; }

    void runOnOperation() override {
        func::FuncOp f = getOperation();
        
        llvm::SmallVector<affine::AffineForOp, 4> loops;
        
        f.walk([&](affine::AffineForOp loop) {
            loops.push_back(loop);
        });

        // Tiling
        for (auto loop : loops) {
            // only outer loops
            if (loop->getParentOfType<affine::AffineForOp>()) {
                continue;
            }

            llvm::SmallVector<affine::AffineForOp, 4> nestedLoops;
            affine::getPerfectlyNestedLoops(nestedLoops, loop);
            if (nestedLoops.empty()) {
                continue;
            }

            llvm::SmallVector<unsigned, 4> tileSizes(nestedLoops.size(), tileSize);

            if (failed(affine::tilePerfectlyNested(nestedLoops, tileSizes))) {
                continue;
            }

            // successfully tiled one nest. Break to avoid re-visiting the new inner loops.
            break;
        }
    }
};
} // namespace

// expose the registration function so inferno-opt.cpp can see it
std::unique_ptr<Pass> createInfernoTilingPass() {
    return std::make_unique<InfernoTilingPass>();
}
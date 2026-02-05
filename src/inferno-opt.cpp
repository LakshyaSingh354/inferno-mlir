#include "mlir/IR/Dialect.h"
#include "mlir/IR/MLIRContext.h"
#include "mlir/InitAllDialects.h"
#include "mlir/Tools/mlir-opt/MlirOptMain.h"
#include "mlir/Pass/Pass.h"
#include "mlir/Pass/PassRegistry.h"
#include "inferno-passes.h"

std::unique_ptr<mlir::Pass> createInfernoTilingPass();

int main(int argc, char **argv) {
    mlir::DialectRegistry registry;
    mlir::registerAllDialects(registry);

    // Register Inferno passes for mlir-opt.
    mlir::registerPass(createInfernoTilingPass);

    return mlir::asMainReturnCode(
        mlir::MlirOptMain(argc, argv, "Inferno Optimizer Driver\n", registry)
    );

}
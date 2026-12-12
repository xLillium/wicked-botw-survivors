#include "wiShaderCompiler.h"
#include <fstream>
#include <filesystem>
#include <cstdio>
#include <cstdlib>

static int compile(int argc,char** argv) {
    if(argc!=4) return 2;
    using namespace wi::graphics;
    wi::shadercompiler::CompilerInput input;
    input.format=ShaderFormat::HLSL6;
    input.minshadermodel=ShaderModel::SM_6_0;
    input.entrypoint=argv[2];
    auto stage=input.entrypoint.substr(input.entrypoint.size()-2);
    input.stage=stage=="VS"?ShaderStage::VS:stage=="PS"?ShaderStage::PS:ShaderStage::CS;
    input.shadersourcefilename=argv[1];
    input.include_directories.push_back(std::filesystem::path(argv[1]).parent_path().generic_string()+"/");
    wi::shadercompiler::CompilerOutput output;
    wi::shadercompiler::Compile(input,output);
    if(!output.error_message.empty()) std::fputs(output.error_message.c_str(),stderr);
    if(!output.IsValid()) return 1;
    std::ofstream file(argv[3],std::ios::binary);
    file.write((const char*)output.shaderdata,output.shadersize);
    file.close();
    return file.good()?0:1;
}
int main(int argc,char** argv) {
    // All DXC objects and the output stream are scoped to compile(). The
    // standalone command does not start a game or use the engine's global
    // subsystems. Skip their process-exit handlers after the file is closed.
    int result=compile(argc,argv);
    std::fflush(nullptr);
    std::quick_exit(result);
}

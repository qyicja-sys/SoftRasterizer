#pragma once

// 多阶段渲染演示的命令行入口。
// 目前实现阶段 1、2（图片），后续阶段在此基础上扩展。
namespace demo {

// 解析参数并执行指定阶段；返回进程退出码。
int runCommandLine(int argc, char** argv);

}  // namespace demo

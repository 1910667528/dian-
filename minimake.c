#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "function.h"


int main(int argc, char *argv[]) {
    int verbose = 0;        // 详细模式标志，0表示未开启
    int help_requested = 0; // 帮助请求标志，0表示未请求
    
    // 任务1: 命令行参数解析
    // 遍历所有命令行参数（从第1个开始，跳过程序名）
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--help") == 0) {  // 如果参数是"--help",设置帮助请求标志
            help_requested = 1;  
        } else if (strcmp(argv[i], "-v") == 0 || strcmp(argv[i], "--verbose") == 0) {
            verbose = 1;  // 设置详细模式标志
        } else {
            // 处理未知参数
            printf("错误: 未知参数 '%s'\n", argv[i]);
            printf("使用 --help 查看用法信息\n");
            return 1;  // 返回错误代码1
        }
    }
    
    if (help_requested) {  // 如果请求了帮助，打印帮助信息
        print_help();      
        return 0;          
    }
    
    // 任务2: 预处理与文件读取
    char processed_lines[MAX_LINES][MAX_LINE_LENGTH];  // 存储处理后的行
    int line_count = 0;  // 行计数器
    
    // 处理Makefile文件
    int result = process_makefile("./Makefile", processed_lines, &line_count, verbose);
    if (result != 0) {  // 如果处理失败，返回错误代码
        return result;   
    }
    
    // 任务3: 静态语法检查
    return grammar_check(processed_lines, &line_count);
}


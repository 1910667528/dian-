#include "function.h"

int main(int argc, char *argv[]) { 
    char *target_name = NULL; // 目标名称指针(指向字符串的地址)
    int verbose = 0; // 详细模式标志
    
    // 解析命令行参数
    if (parse_arguments(argc, argv, &verbose, &target_name) != 0) { // 调用参数解析函数
        return 1;
    }
    // 处理Makefile文件
    char processed_lines[MAX_LINES][MAX_LINE_LENGTH]; // 存储处理后的行
    int line_count = 0; // 行计数器
    
    if (process_makefile("./Makefile", processed_lines, &line_count, verbose) != 0) { // 调用文件处理函数
        return 1;
    }
    
    // 语法检查
    if (grammar_check(processed_lines, line_count) != 0) { // 调用语法检查函数
        return 1;
    }
    
    // 解析规则
    ParseResult parse_result; // 解析结果结构
    if (parse_rules(processed_lines, line_count, &parse_result) != 0) { // 调用规则解析函数
        return 1;
    }
    
    // 验证依赖
    if (validate_dependencies(&parse_result) != 0) { // 调用依赖验证函数
        return 1;
    }
    
    // 如果指定了目标，执行构建
    if (target_name != NULL) { // 检查是否指定了目标
        return execute_target(&parse_result, target_name); // 调用执行函数
    } else { // 如果没有指定目标
        printf("No target specified. Use: %s <target>\n", argv[0]); // 提示用法
        printf("Available targets:\n"); // 显示可用目标
        for (int i = 0; i < parse_result.rule_count; i++) { // 遍历所有规则
            printf("  %s\n", parse_result.rules[i].target);
        }
        return 0;
    }
}
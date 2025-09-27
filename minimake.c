// minimake.c（主程序）
#include "function.h"  // 包含自定义头文件

int main(int argc, char *argv[]) {  // 主函数入口
    int verbose = 0;  // 详细模式标志
    char *target_name = NULL;  // 目标名称指针
    
    // 解析命令行参数
    if (parse_arguments(argc, argv, &verbose, &target_name) != 0) {  // 调用参数解析函数
        return 1;  // 如果出错返回1
    }
    
    // 处理Makefile文件
    char processed_lines[MAX_LINES][MAX_LINE_LENGTH];  // 存储处理后的行
    int line_count = 0;  // 行计数器
    
    if (process_makefile("./Makefile", processed_lines, &line_count, verbose) != 0) {  // 调用文件处理函数
        return 1;  // 如果出错返回1
    }
    
    // 语法检查
    if (grammar_check(processed_lines, line_count) != 0) {  // 调用语法检查函数
        return 1;  // 如果出错返回1
    }
    
    // 解析规则
    ParseResult parse_result;  // 解析结果结构体
    if (parse_rules(processed_lines, line_count, &parse_result) != 0) {  // 调用规则解析函数
        return 1;  // 如果出错返回1
    }
    
    // 验证依赖
    if (validate_dependencies(&parse_result) != 0) {  // 调用依赖验证函数
        return 1;  // 如果出错返回1
    }
    
    // 阶段三：构建依赖图
    DependencyGraph graph;  // 依赖图结构体
    if (build_dependency_graph(&parse_result, &graph) != 0) {  // 调用构建依赖图函数
        return 1;  // 如果出错返回1
    }
    
    // 检查循环依赖
    if (check_circular_dependency(&graph) != 0) {  // 调用循环依赖检查函数
        printf("Error: Circular dependency detected!\n");  // 输出错误信息
        return 1;  // 返回错误
    }
    
    // 拓扑排序
    int sorted_order[MAX_TARGETS];  // 排序结果数组
    int sorted_count = topological_sort(&graph, sorted_order);  // 调用拓扑排序函数
    
    if (sorted_count == -1) {  // 检查排序结果
        printf("Error: Failed to perform topological sort\n");  // 输出错误信息
        return 1;  // 返回错误
    }
    
    // 输出构建顺序
    printf("Topological Build Order:\n");  // 输出标题
    for (int i = 0; i < sorted_count; i++) {  // 遍历排序结果
        printf("%d. %s\n", i + 1, graph.nodes[sorted_order[i]]->name);  // 输出构建顺序
    }
    
    // 执行构建
    if (target_name != NULL) {  // 如果指定了目标
        return execute_build_sequence(&parse_result, sorted_order, sorted_count);  // 调用执行构建序列函数
    } else {  // 如果没有指定目标
        printf("No target specified. Use: %s <target>\n", argv[0]);  // 输出用法提示
        printf("Available targets:\n");  // 输出可用目标标题
        for (int i = 0; i < parse_result.rule_count; i++) {  // 遍历所有规则
            printf("  %s\n", parse_result.rules[i].target);  // 输出目标名称
        }
        return 0;  // 正常退出
    }
}
// function.c（功能实现）
#include "function.h"  // 包含自定义头文件

void print_help(void) {  // 打印帮助信息函数
    printf("  --help     显示帮助信息\n");  // 输出帮助选项
    printf("  -v, --verbose  启用详细模式，输出清理后的文本\n");  // 输出详细模式选项
      printf("  <target>   指定要构建的目标\n"); // 目标选项
    printf("\n");

}

int parse_arguments(int argc, char *argv[], int *verbose, char **target_name) {  // 解析命令行参数函数
    *target_name = NULL;  // 初始化目标名称为NULL
    
    for (int i = 1; i < argc; i++) {  // 遍历所有参数（从1开始，跳过程序名）
        if (strcmp(argv[i], "--help") == 0) {  // 如果参数是--help
            print_help();  // 调用帮助函数
            return 0;  // 返回成功
        } else if (strcmp(argv[i], "-v") == 0 || strcmp(argv[i], "--verbose") == 0) {  // 如果参数是-v或--verbose
            *verbose = 1;  // 设置详细模式标志
        } else {  // 其他参数
            if (*target_name == NULL) {  // 如果还没有设置目标名称
                *target_name = argv[i];  // 设置目标名称
            } else {  // 如果已经有目标名称
                printf("错误: 未知参数 '%s'\n", argv[i]);  // 报错
                printf("使用 --help 查看用法信息\n");  // 提示使用帮助
                return 1;  // 返回错误
            }
        }
    }
    return 0;  // 返回成功
}

int is_whitespacecharacter_onlyhas(const char *line) {  // 检查是否只有空白字符函数
    for (int i = 0; line[i] != '\0'; i++) {
        if (!isspace(line[i])) { 
            return 0;
        }
    }
    return 1;
}

void remove_trailing_whitespace(char *line) {  // 去除行尾空白函数
    int len = strlen(line); 
    while (len > 0 && isspace(line[len - 1])) { 
        line[len - 1] = '\0'; 
        len--; 
    }
}

void remove_comments(char *line) {  // 移除注释函数
    char *comment_start = strchr(line, '#'); 
    if (comment_start != NULL) { 
        *comment_start = '\0'; 
    }
}

int process_makefile(const char *filename, char lines[][MAX_LINE_LENGTH], int *line_count, int verbose) {  // 处理Makefile文件函数
    FILE *file = fopen(filename, "r");  // 以只读方式打开文件
    if (file == NULL) { 
        printf("错误: 无法打开文件 '%s'\n", filename); 
        return 1; 
    }
    
    char buffer[MAX_LINE_LENGTH];  // 读取缓冲区
    *line_count = 0;  // 初始化行计数器
    
    while (fgets(buffer, sizeof(buffer), file) != NULL && *line_count < MAX_LINES) {  // 逐行读取文件
        buffer[strcspn(buffer, "\n")] = '\0';  // 去除换行符
        remove_comments(buffer);  // 移除注释
        remove_trailing_whitespace(buffer);  // 去除行尾空白
        
        if (is_whitespacecharacter_onlyhas(buffer)) {  // 如果是空行
            continue; // 跳过
        }
        
        strncpy(lines[*line_count], buffer, MAX_LINE_LENGTH);  // 复制到结果数组
        (*line_count)++;  // 行计数器加1
    }
    
    fclose(file);  // 关闭文件
    
    if (verbose) {  // 如果启用详细模式
        FILE *output = fopen("Minimake_cleared.mk", "w");  // 创建输出文件
        if (output == NULL) {  // 如果创建失败
            printf("错误: 无法创建输出文件 Minimake_cleared.mk\n");
            return 1;
        }
        
        for (int i = 0; i < *line_count; i++) {  // 遍历所有处理后的行
            fprintf(output, "%s\n", lines[i]);  // 写入输出文件
        }
        
        fclose(output);
        printf("清理后的 Makefile 已保存到 Minimake_cleared.mk\n");
    }
    
    return 0;
}

int grammar_check(char lines[][MAX_LINE_LENGTH], int line_count) {  // 语法检查函数
    int has_error = 0;  // 错误标志
    int command = 0;  // 状态标志：0=期待目标行，1=期待命令
    
    for (int i = 0; i < line_count; i++) {  // 遍历所有行
        char *line = lines[i]; 
        
        if (command) {  // 如果当前期待命令
            if (line[0] == '\t') {  // 如果以Tab开头
                command = 1;  // 继续保持期待命令状态
            } else {  // 如果不是Tab开头
                char *colon = strchr(line, ':');  // 检查是否有冒号
                if (colon != NULL) {  // 如果有冒号
                    command = 1;  // 切换到期待命令状态
                } else {  // 既不是命令也不是目标
                    printf("Line%d: Command found before rule\n", i + 1);  // 报错
                    has_error = 1;  // 设置错误标志
                }
            }
        } else {  // 如果当前期待目标行
            char *colon = strchr(line, ':');  // 检查是否有冒号
            if (colon == NULL) {  // 如果没有冒号
                printf("Line%d: Missing colon in target definition\n", i + 1);  // 报错
                has_error = 1;  // 设置错误标志
            } else {  // 有冒号
                command = 1;  // 切换到期待命令状态
            }
        }
    }
    
    return has_error;  // 返回错误状态
}

int parse_rules(char lines[][MAX_LINE_LENGTH], int line_count, ParseResult *result) {  // 解析规则函数
    result->rule_count = 0;  // 初始化规则计数器
    int current_line = 0;  // 当前行索引
    
    while (current_line < line_count) {  // 遍历所有行
        char *line = lines[current_line];  // 获取当前行
        
        char *colon = strchr(line, ':');  // 查找冒号
        if (colon == NULL) {  // 如果没有冒号
            current_line++;  // 移动到下一行
            continue;  // 跳过
        }
        
        Rule rule;  // 创建规则结构体
        memset(&rule, 0, sizeof(Rule));  // 初始化规则结构体
        rule.line_number = current_line + 1;  // 设置行号
        
        *colon = '\0';  // 在冒号位置截断字符串
        strncpy(rule.target, line, MAX_NAME_LENGTH - 1);  // 复制目标名称
        remove_trailing_whitespace(rule.target);  // 去除目标名称的空白
        
        for (int i = 0; i < result->rule_count; i++) {  // 检查重复目标
            if (strcmp(result->rules[i].target, rule.target) == 0) {  // 比较目标名称
                printf("Line%d: Duplicate target definition '%s'\n", current_line + 1, rule.target);  // 报错
                return 1;  // 返回错误
            }
        }
        
        char *deps_start = colon + 1;  // 依赖部分开始位置
        char *token = strtok(deps_start, " \t");  // 分割依赖
        rule.dep_count = 0;  // 初始化依赖计数器
        
        while (token != NULL && rule.dep_count < MAX_DEPS) {  // 遍历所有依赖
            strncpy(rule.dependencies[rule.dep_count].name, token, MAX_NAME_LENGTH - 1);  // 复制依赖名称
            rule.dep_count++;  // 依赖计数器加1
            token = strtok(NULL, " \t");  // 获取下一个依赖
        }
        
        rule.cmd_count = 0;  // 初始化命令计数器
        current_line++;  // 移动到下一行
        
        while (current_line < line_count && lines[current_line][0] == '\t') {  // 处理命令（以Tab开头）
            if (rule.cmd_count < MAX_CMDS) {  // 检查命令数量限制
                strncpy(rule.commands[rule.cmd_count].command, lines[current_line] + 1, MAX_LINE_LENGTH - 1);  // 复制命令（跳过Tab）
                rule.cmd_count++;  // 命令计数器加1
            }
            current_line++;  // 移动到下一行
        }
        
        if (result->rule_count < MAX_TARGETS) {  // 检查规则数量限制
            result->rules[result->rule_count] = rule;  // 添加规则到结果
            result->rule_count++;  // 规则计数器加1
        }
    }
    
    return 0;  // 返回成功
}

int file_exists(const char *filename) {  // 检查文件是否存在函数
    return access(filename, F_OK) == 0;  // 使用access系统调用
}

int target_exists(ParseResult *result, const char *target_name) {  // 检查目标是否存在函数
    for (int i = 0; i < result->rule_count; i++) {  // 遍历所有规则
        if (strcmp(result->rules[i].target, target_name) == 0) {  // 比较目标名称
            return 1;  // 如果找到返回true
        }
    }
    return 0;  // 如果没找到返回false
}

int validate_dependencies(ParseResult *result) {  // 验证依赖函数
    int has_error = 0;  // 错误标志
    
    for (int i = 0; i < result->rule_count; i++) {  // 遍历所有规则
        Rule *rule = &result->rules[i];  // 获取当前规则
        
        for (int j = 0; j < rule->dep_count; j++) {  // 遍历所有依赖
            Dependency *dep = &rule->dependencies[j];  // 获取当前依赖
            
            if (file_exists(dep->name)) {  // 如果是文件
                dep->is_file = 1;  // 标记为文件
                continue;  // 继续下一个依赖
            }
            
            if (target_exists(result, dep->name)) {  // 如果是已定义的目标
                dep->is_file = 0;  // 标记为目标
                continue;  // 继续下一个依赖
            }
            
            printf("Line%d: Invalid dependency '%s'\n", rule->line_number, dep->name);  // 报错：无效依赖
            has_error = 1;  // 设置错误标志
        }
    }
    
    return has_error;  // 返回错误状态
}

int build_dependency_graph(ParseResult *result, DependencyGraph *graph) {  // 构建依赖图函数
    graph->node_count = 0;  // 初始化节点计数器
    
    for (int i = 0; i < MAX_TARGETS; i++) {  // 初始化邻接矩阵
        for (int j = 0; j < MAX_TARGETS; j++) {
            graph->adjacency_matrix[i][j] = 0;  // 所有元素设为0
        }
    }
    
    for (int i = 0; i < result->rule_count; i++) {  // 创建所有目标节点
        GraphNode *node = malloc(sizeof(GraphNode));  // 分配节点内存
        if (!node) {  // 检查内存分配
            printf("Error: Memory allocation failed\n");  // 输出错误信息
            return 1;  // 返回错误
        }
        
        strcpy(node->name, result->rules[i].target);  // 复制目标名称
        node->index = i;  // 设置节点索引
        node->visited = 0;  // 初始化访问标记
        node->in_degree = 0;  // 初始化入度
        node->dependencies = malloc(sizeof(GraphNode*) * MAX_DEPS);  // 分配依赖数组内存
        node->dep_count = 0;  // 初始化依赖数量
        
        graph->nodes[graph->node_count++] = node;  // 添加节点到图
    }
    
    int build_dependency_graph(ParseResult *result, DependencyGraph *graph) {
    
    // 建立依赖关系
    for (int i = 0; i < result->rule_count; i++) {
        Rule *rule = &result->rules[i];
        GraphNode *target_node = graph->nodes[i];
        
        for (int j = 0; j < rule->dep_count; j++) {
            Dependency *dep = &rule->dependencies[j];
            
            if (dep->is_file == 0) {  // 目标依赖
                for (int k = 0; k < graph->node_count; k++) {
                    if (strcmp(graph->nodes[k]->name, dep->name) == 0) {
                        target_node->dependencies[target_node->dep_count++] = graph->nodes[k];
                        graph->adjacency_matrix[i][k] = 1;
                        graph->nodes[k]->in_degree++;  // 增加依赖节点的入度
                        break;
                    }
                }
            }
        }
    }
    return 0;
}
    
    return 0; 
}

int topological_sort(DependencyGraph *graph, int sorted_order[]) {  // 拓扑排序函数
    int queue[MAX_TARGETS];  // 队列数组
    int front = 0, rear = 0;  // 队列前后指针
    int sorted_count = 0;  // 排序计数器
    
    for (int i = 0; i < graph->node_count; i++) {  // 找到所有入度为0的节点
        if (graph->nodes[i]->in_degree == 0) {  // 检查入度是否为0
            queue[rear++] = i;  // 加入队列
        }
    }
    
    while (front < rear) {  // 处理队列
        int current = queue[front++];  // 出队列
        sorted_order[sorted_count++] = current;  // 加入排序结果
        
        for (int i = 0; i < graph->node_count; i++) {  // 遍历所有节点
            if (graph->adjacency_matrix[current][i]) {  // 检查是否有边
                graph->nodes[i]->in_degree--;  // 减少入度
                if (graph->nodes[i]->in_degree == 0) {  // 如果入度变为0
                    queue[rear++] = i;  // 加入队列
                }
            }
        }
    }
    
    if (sorted_count != graph->node_count) {  // 检查是否有环
        return -1;  // 有环返回错误
    }
    
    return sorted_count;  // 返回排序数量
}

int check_circular_dependency(DependencyGraph *graph) {
    for (int i = 0; i < graph->node_count; i++) {
        graph->nodes[i]->visited = 0;
    }
    
    for (int i = 0; i < graph->node_count; i++) {
        if (graph->nodes[i]->visited == 0) {
            if (dfs_check_cycle(graph, i, -1) == 1) {
                return 1;
            }
        }
    }
    return 0;
}

int dfs_check_cycle(DependencyGraph *graph, int node_index, int parent_index) {
    graph->nodes[node_index]->visited = 1;
    
    // 正确：检查当前节点依赖了哪些节点
    for (int k = 0; k < graph->node_count; k++) {
        if (graph->adjacency_matrix[k][node_index]) {  // 修正：matrix[k][node_index]
            if (graph->nodes[k]->visited == 0) {
                if (dfs_check_cycle(graph, k, node_index)) {
                    return 1;
                }
            } else if (k != parent_index) {
                return 1;  // 发现回边，存在循环
            }
        }
    }
    return 0;
}

time_t get_file_mod_time(const char *filename) {  // 获取文件修改时间函数
    struct stat file_stat;  // 文件状态结构体
    if (stat(filename, &file_stat) == 0) {  // 获取文件状态
        return file_stat.st_mtime;  // 返回修改时间
    }
    return 0;  // 失败返回0
}

int needs_rebuild(const char *target, const char **dependencies, int dep_count) {  // 检查是否需要重建函数
    if (!file_exists(target)) {  // 目标文件不存在
        return 1;  // 需要重建
    }
    
    time_t target_time = get_file_mod_time(target);  // 获取目标修改时间
    
    for (int i = 0; i < dep_count; i++) {  // 遍历所有依赖文件
        time_t dep_time = get_file_mod_time(dependencies[i]);  // 获取依赖文件修改时间
        if (dep_time > target_time) {  // 如果依赖文件比目标文件新
            return 1;  // 需要重建
        }
    }
    
    return 0;  // 不需要重建
}

int execute_build_sequence(ParseResult *result, int *build_order, int order_count) {  // 执行构建序列函数
    for (int i = 0; i < order_count; i++) {  // 按拓扑顺序遍历所有目标
        int rule_index = build_order[i];  // 获取规则索引
        Rule *rule = &result->rules[rule_index];  // 获取当前规则
        
        const char *deps[MAX_DEPS];  // 文件依赖数组
        int file_dep_count = 0;  // 文件依赖计数器
        
        for (int j = 0; j < rule->dep_count; j++) {  // 遍历所有依赖
            if (rule->dependencies[j].is_file) {  // 如果是文件依赖
                deps[file_dep_count++] = rule->dependencies[j].name;  // 添加到文件依赖数组
            }
        }
        
        if (needs_rebuild(rule->target, deps, file_dep_count)) {  // 检查是否需要重建
            printf("Building: %s\n", rule->target);  // 输出构建信息
            
            for (int k = 0; k < rule->cmd_count; k++) {  // 执行所有命令
                printf("Executing: %s\n", rule->commands[k].command);  // 输出执行的命令
                
                int result_code = system(rule->commands[k].command);  // 执行系统命令
                if (result_code != 0) {  // 如果命令执行失败
                    printf("Command failed with code: %d\n", result_code);  // 输出错误信息
                    return result_code;  // 返回错误代码
                }
            }
            
            printf("Target '%s' built successfully\n", rule->target);  // 输出构建成功信息
        } else {
            printf("Up-to-date: %s\n", rule->target);  // 输出文件已是最新信息
        }
    }
    
    return 0;  // 返回成功
}
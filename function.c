#include "function.h"

void print_help(void) { // 打印帮助信息函数
    printf("  --help     显示帮助信息\n"); // 帮助选项
    printf("  -v, --verbose  启用详细模式，输出清理后的文本\n"); // 详细模式选项
    printf("  <target>   指定要构建的目标\n"); // 目标选项
    printf("\n"); 
}

int parse_arguments(int argc, char *argv[], int *verbose, char **target_name) { // 参数解析函数
    *target_name = NULL; // 初始化目标名称为NULL
    
    for (int i = 1; i < argc; i++) { // 遍历所有参数（从1开始，跳过程序名）
        if (strcmp(argv[i], "--help") == 0) { // 如果参数是--help
            print_help();
            return 0;
        } else if (strcmp(argv[i], "-v") == 0 || strcmp(argv[i], "--verbose") == 0) { // 如果参数是-v或--verbose
            *verbose = 1; 
        } else {
            if (*target_name == NULL) { // 如果还没有设置目标名称
                *target_name = argv[i]; // 设置目标名称
            } else { // 如果已经有目标名称
                printf("错误: 未知参数 '%s'\n", argv[i]);
                printf("使用 --help 查看用法信息\n");
                return 1;
            }
        }
    }
    return 0;
}

int is_whitespacecharacter_onlyhas(const char *line) { // 检查是否只有空白字符
    for (int i = 0; line[i] != '\0'; i++) {
        if (!isspace(line[i])) {
            return 0;
        }
    }
    return 1;
}

void remove_trailing_whitespace(char *line) { // 去除行尾空白
    int len = strlen(line);
    while (len > 0 && isspace(line[len - 1])) {
        line[len - 1] = '\0';
        len--; 
    }
}

void remove_comments(char *line) { // 移除注释
    char *comment_start = strchr(line, '#');
    if (comment_start != NULL) {
        *comment_start = '\0';
    }
}

int process_makefile(const char *filename, char lines[][MAX_LINE_LENGTH], int *line_count, int verbose) { // 处理Makefile文件
    FILE *file = fopen(filename, "r");
    if (file == NULL) {
        printf("错误: 无法打开文件 '%s'\n", filename);
        return 1;
    }
    
    char buffer[MAX_LINE_LENGTH]; 
    *line_count = 0;
    
    while (fgets(buffer, sizeof(buffer), file) != NULL && *line_count < MAX_LINES) { // 逐行读取文件
        buffer[strcspn(buffer, "\n")] = '\0'; // 去除换行符
        remove_comments(buffer); // 移除注释
        remove_trailing_whitespace(buffer); // 去除行尾空白
        
        if (is_whitespacecharacter_onlyhas(buffer)) { // 如果是空行
            continue; // 跳过
        }
        
        strncpy(lines[*line_count], buffer, MAX_LINE_LENGTH); // 复制到结果数组
        (*line_count)++; // 行计数器加1
    }
    
    fclose(file);
    
    if (verbose) { // 如果启用详细模式
        FILE *output = fopen("Minimake_cleared.mk", "w"); // 创建输出文件
        if (output == NULL) { 
            printf("错误: 无法创建输出文件 Minimake_cleared.mk\n"); 
            return 1; 
        }
        
        for (int i = 0; i < *line_count; i++) { // 遍历所有处理后的行
            fprintf(output, "%s\n", lines[i]); // 写入输出文件
        }
        
        fclose(output); // 关闭输出文件
        printf("清理后的 Makefile 已保存到 Minimake_cleared.mk\n"); 
    }
    
    return 0; 
}

int grammar_check(char lines[][MAX_LINE_LENGTH], int line_count) { // 语法检查函数
    int has_error = 0; // 错误标志
    int command = 0; // 状态标志：0=期待目标行，1=期待命令
    
    for (int i = 0; i < line_count; i++) { // 遍历所有行
        char *line = lines[i]; // 获取当前行
        
        if (command) { // 如果当前期待命令
            if (line[0] == '\t') { // 如果以Tab开头
                command = 1; // 继续保持期待命令状态
            } else {
                char *colon = strchr(line, ':'); // 检查是否有冒号
                if (colon != NULL) { // 如果有冒号
                    command = 1; // 切换到期待命令状态
                } else {
                    printf("Line%d: Command found before rule\n", i + 1);
                    has_error = 1;
                }
            }
        } else { // 如果当前期待目标行
            char *colon = strchr(line, ':'); // 检查是否有冒号
            if (colon == NULL) { // 如果没有冒号
                printf("Line%d: Missing colon in target definition\n", i + 1);
                has_error = 1;
            } else { // 有冒号
                command = 1; // 切换到期待命令状态
            }
        }
    }
    
    return has_error;
}

int parse_rules(char lines[][MAX_LINE_LENGTH], int line_count, ParseResult *result) { // 规则解析函数
    result->rule_count = 0; // 初始化规则计数器
    int current_line = 0; // 当前行索引
    
    while (current_line < line_count) { // 遍历所有行
        char *line = lines[current_line];
        
        char *colon = strchr(line, ':'); // 查找冒号
        if (colon == NULL) { 
            current_line++; //如果没有冒号移动到下一行
            continue; // 跳过
        }
        //采用临时变量，防止直接解析遗留错误

        Rule rule; // 创建规则结构
        memset(&rule, 0, sizeof(Rule)); // 初始化规则结构
        rule.line_number = current_line + 1; // 设置行号
        
        *colon = '\0'; // 在冒号位置截断字符串
        strncpy(rule.target, line, MAX_NAME_LENGTH - 1); // 复制目标名称
        remove_trailing_whitespace(rule.target); // 去除目标名称的空白
        
        for (int i = 0; i < result->rule_count; i++) { // 检查重复目标
            if (strcmp(result->rules[i].target, rule.target) == 0) { // 如果目标已存在
                printf("Line%d: Duplicate target definition '%s'\n", current_line + 1, rule.target);
                return 1;
            }
        }
        
        char *deps_start = colon + 1; // 依赖部分开始位置
        char *token = strtok(deps_start, " \t"); // 用空格和制表符分割（返回分割的子字符串）
        rule.dep_count = 0; // 初始化依赖计数器
        
        while (token != NULL && rule.dep_count < MAX_DEPS) { // 遍历所有依赖
            strncpy(rule.dependencies[rule.dep_count].name, token, MAX_NAME_LENGTH - 1); // 复制依赖名称
            rule.dep_count++; // 依赖计数器加1
            token = strtok(NULL, " \t"); // 获取下一个依赖（继续从上个位置开始分割）
        }
        
        rule.cmd_count = 0; // 初始化命令计数器
        current_line++; // 移动到下一行
        
        while (current_line < line_count && lines[current_line][0] == '\t') { // 处理命令（以Tab开头）
            if (rule.cmd_count < MAX_CMDS) { // 检查命令数量限制
                strncpy(rule.commands[rule.cmd_count].command, lines[current_line] + 1, MAX_LINE_LENGTH - 1); // 复制命令（地址+1跳过Tab）
                rule.cmd_count++; // 命令计数器加1
            }
            current_line++; // 移动到下一行
        }
        
        if (result->rule_count < MAX_TARGETS) { // 检查规则数量限制
            result->rules[result->rule_count] = rule; // 添加规则到结果
            result->rule_count++; // 规则计数器加1
        }
    }
    
    return 0;
}

int file_exists(const char *filename) { // 检查文件是否存在
    return access(filename, F_OK) == 0; // 使用access系统调用
}

int target_exists(ParseResult *result, const char *target_name) { // 检查目标是否存在
    for (int i = 0; i < result->rule_count; i++) { // 遍历所有规则
        if (strcmp(result->rules[i].target, target_name) == 0) { // 比较目标名称
            return 1;
        }
    }
    return 0;
}

int validate_dependencies(ParseResult *result) { // 验证依赖函数
    int has_error = 0; // 错误标志
    
    for (int i = 0; i < result->rule_count; i++) { // 遍历所有规则
        Rule *rule = &result->rules[i]; // 获取当前规则
        
        for (int j = 0; j < rule->dep_count; j++) { // 遍历所有依赖
            Dependency *dep = &rule->dependencies[j]; // 获取当前依赖
            
            if (file_exists(dep->name)) { // 如果是文件
                dep->is_file = 1; // 标记为文件
                continue; // 继续下一个依赖
            }
            
            if (target_exists(result, dep->name)) { // 如果是已定义的目标
                dep->is_file = 0; // 标记为目标
                continue; // 继续下一个依赖
            }
            
            printf("Line%d: Invalid dependency '%s'\n", rule->line_number, dep->name);
            has_error = 1;
        }
    }
    
    return has_error;
}

int execute_target(ParseResult *result, const char *target_name) { // 执行目标函数
    Rule *target_rule = NULL; // 目标规则指针
    
    for (int i = 0; i < result->rule_count; i++) { // 查找目标规则
        if (strcmp(result->rules[i].target, target_name) == 0) { // 比较目标名称
            target_rule = &result->rules[i]; // 找到规则
            break;
        }
    }
    
    if (target_rule == NULL) { // 如果没找到
        printf("Error: Target '%s' not found\n", target_name);
        return 1;
    }
    
    printf("Building target: %s\n", target_name); // 提示开始构建
    
    for (int i = 0; i < target_rule->cmd_count; i++) { // 执行所有命令
        printf("Executing: %s\n", target_rule->commands[i].command); // 提示执行命令
        
        int result_code = system(target_rule->commands[i].command); // 执行系统命令
        if (result_code != 0) {
            printf("Command failed with code: %d\n", result_code);
            return result_code;
        }
    }
    
    printf("Target '%s' built successfully\n", target_name);
    return 0;
}
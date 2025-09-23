#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "function.h"


// 打印帮助信息函数
void print_help() {
    printf("选项如下:\n");
    printf("  --help     显示帮助信息\n");
    printf("  -v, --verbose  开启详细模式，输出清理后的文本\n");
    printf("\n该程序读取当前目录下的 Makefile 文件，进行预处理和语法检查。\n");
}

// 检查字符串是否只包含空白字符
int is_whitespacecharacter_onlyhas(const char *line) {
    for (int i = 0; line[i] != '\0'; i++) {  // 遍历字符串每个字符
        if (!isspace(line[i])) {  // 如果不是空白字符直接返回
            return 0;  
        }
    }
    return 1;  // 全部都是空白字符，返回true
}

// 去除行尾的空白字符
void remove_trailing_whitespace(char *line) {
    int len = strlen(line);  // 获取字符串长度
    // 从字符串末尾向前循环遍历，遇到空白字符就截断
    while (isspace(line[len - 1])) {
        line[len - 1] = '\0'; 
        len--; 
    }
}

// 移除注释（#后面的内容）
void remove_comments(char *line) {
    char *comment_start = strchr(line, '#');  // 查找#字符的位置
    if (comment_start != NULL) {  // 如果找到#，在#位置截断字符串
        *comment_start = '\0';
    }
}

// 处理Makefile文件的主要函数
int process_makefile(const char *filename, char lines[][MAX_LINE_LENGTH], int *line_count, int verbose) {
    FILE *file = fopen(filename, "r");  // 以只读方式打开文件
    if (file == NULL) { 
        printf("错误: 无法打开文件 '%s'\n", filename);
        return 1; 
    }
    char buffer[MAX_LINE_LENGTH];  // 读取缓冲区
    *line_count = 0;  // 初始化行计数器
    
    // 当​​成功从文件中读取一行数据​​并且​​已处理行数未超过最大限制时，继续循环(即使是空白行也会有换行符，继续循环)
    while (fgets(buffer, sizeof(buffer), file) != NULL && *line_count < MAX_LINES) {
        // 去除行尾的换行符
        buffer[strcspn(buffer, "\n")] = '\0';
        
        // 移除注释（#后面的内容）
        remove_comments(buffer);
        
        // 去除行尾空格
        remove_trailing_whitespace(buffer);
        
        // 跳过空行或只包含空白字符的行
        if (is_whitespacecharacter_onlyhas(buffer)) {
            continue;
        }
        
        // 保存处理后的行到数组
        strncpy(lines[*line_count], buffer, MAX_LINE_LENGTH);
        (*line_count)++;  // 行计数器加1
    }
    
    fclose(file); 
    
    // 如果启用详细模式，输出清理后的文本到文件
    if (verbose) {
        FILE *output = fopen("Minimake_cleared.mk", "w");  // 以写入方式打开输出文件
        if (output == NULL) {  
            printf("错误: 无法创建输出文件 Minimake_cleared.mk\n");
            return 1;
        }
        
        // 将处理后的所有行写入输出文件
        for (int i = 0; i < *line_count; i++) {
            fprintf(output, "%s\n", lines[i]);
        }
        
        fclose(output); 
        printf("清理后的 Makefile 已保存到 Minimake_cleared.mk\n");
    }
    
    return 0;
}

// 语法检查函数
int grammar_check(char lines[][MAX_LINE_LENGTH], int *line_count) {
    int has_error = 0;
    int command = 0; // 0: 期待目标行, 1: 期待命令或新目标
    
    for (int i = 0; i < *line_count; i++) {
        char *line = lines[i];
        
        if (command) {
            // 检查是否是命令（以Tab开头）
            if (line[0] == '\t') {
                // 这是有效的命令
                command = 1; // 继续期待命令
            } else {
                // 检查是否是新的目标行
                char *colon = strchr(line, ':');
                if (colon != NULL) {
                    // 这是新的目标行
                    command = 1; // 下一行应该期待命令
                } else {
                    printf("Line%d: Command found before rule\n", i + 1);
                    has_error = 1;
                }
            }
        } else {
            // 检查目标行
            char *colon = strchr(line, ':');
            if (colon == NULL) {
                printf("Line%d: Missing colon in target definition\n", i + 1);
                has_error = 1;
            } else {
                command = 1; // 下一行应该期待命令
            }
        }
        
        // 额外的检查：确保命令以Tab开头而不是空格
        if (strlen(line) > 0 && line[0] != '\t' && line[0] != '\0') {
            // 这应该是一个目标行，检查是否有冒号
            char *colon = strchr(line, ':');
            if (colon == NULL) {
                printf("Line%d: Missing colon in target definition\n", i + 1);
                has_error = 1;
            }
        } else if (strlen(line) > 0 && line[0] != '\t' && line[0] != '\0') {
            // 检查是否是空格而不是Tab
            if (isspace(line[0]) && line[0] != '\t') {
                printf("Line%d: Command should start with tab, not spaces\n", i + 1);
                has_error = 1;
            }
        }
    }
    
    return has_error;
}
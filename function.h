#ifndef MINIMAKE_H
#define MINIMAKE_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_LINE_LENGTH 100  // 每行最大长度
#define MAX_LINES 100        // 最大行数

void print_help(); // 打印帮助的有关信息 
int is_whitespacecharacter_onlyhas(const char *line);  // 检查是否只有空白字符
void remove_trailing_whitespace(char *line); // 去除行尾空白
void remove_comments(char *line);          // 移除注释
int process_makefile(const char *filename, char lines[][MAX_LINE_LENGTH], int *line_count, int verbose); // 处理Makefile
int grammar_check(char lines[][MAX_LINE_LENGTH], int *line_count); // 语法检查


#endif

#ifndef MINIMAKE_H
#define MINIMAKE_H

#include <stdio.h>
#include <stdlib.h> 
#include <string.h> 
#include <ctype.h>
#include <dirent.h> 
#include <unistd.h> 
#include <sys/stat.h> 
#include <time.h>

#define MAX_LINE_LENGTH 100  // 每行最大长度
#define MAX_LINES 100  // 最大行数限制
#define MAX_TARGETS 100  // 最大目标数量
#define MAX_DEPS 20  // 每个目标最大依赖数
#define MAX_CMDS 10  // 每个目标最大命令数
#define MAX_NAME_LENGTH 32  // 名称最大长度

// 依赖项结构
typedef struct {
    char name[MAX_NAME_LENGTH];  // 依赖名称
    int is_file;  // 标识：1=文件, 0=目标
} Dependency;

// 命令结构
typedef struct {
    char command[MAX_LINE_LENGTH]; 
} Command;

// 规则结构
typedef struct {
    char target[MAX_NAME_LENGTH];  // 目标名称
    Dependency dependencies[MAX_DEPS];  // 依赖数组
    int dep_count;  // 依赖数量
    Command commands[MAX_CMDS];  // 命令数组
    int cmd_count;  // 命令数量
    int line_number;  // 行号（用于错误报告）
} Rule;

// 解析结果结构
typedef struct {
    Rule rules[MAX_TARGETS];  // 规则数组
    int rule_count;  // 规则数量
} ParseResult;

// 图节点结构
typedef struct GraphNode {
    char name[MAX_NAME_LENGTH];  // 节点名称
    int index;  // 节点索引
    int visited;  // 访问标记
    int in_degree;  // 入度（被依赖次数）
    struct GraphNode **dependencies;  // 依赖节点指针数组
    int dep_count;  // 依赖数量
} GraphNode;

// 图结构
typedef struct {
    GraphNode *nodes[MAX_TARGETS];  // 节点指针数组
    int node_count;  // 节点数量
    int adjacency_matrix[MAX_TARGETS][MAX_TARGETS];  // 邻接矩阵
} DependencyGraph;

void print_help(void);  // 打印帮助信息
int parse_arguments(int argc, char *argv[], int *verbose, char **target_name);  // 解析命令行参数
int process_makefile(const char *filename, char lines[][MAX_LINE_LENGTH], int *line_count, int verbose);  // 处理Makefile文件
int grammar_check(char lines[][MAX_LINE_LENGTH], int line_count);  // 语法检查
int parse_rules(char lines[][MAX_LINE_LENGTH], int line_count, ParseResult *result);  // 解析规则
int validate_dependencies(ParseResult *result);  // 验证依赖
int execute_target(ParseResult *result, const char *target_name);  // 执行目标
int is_whitespacecharacter_onlyhas(const char *line);  // 检查是否只有空白字符
void remove_trailing_whitespace(char *line);  // 去除行尾空白
void remove_comments(char *line);  // 移除注释
int file_exists(const char *filename);  // 检查文件是否存在
int target_exists(ParseResult *result, const char *target_name);  // 检查目标是否存在

int build_dependency_graph(ParseResult *result, DependencyGraph *graph);  // 构建依赖图
int topological_sort(DependencyGraph *graph, int sorted_order[]);  // 拓扑排序
int check_circular_dependency(DependencyGraph *graph);  // 检查循环依赖
int dfs_check_cycle(DependencyGraph *graph, int node_index, int parent_index);  // DFS检查循环
int needs_rebuild(const char *target, const char **dependencies, int dep_count);  // 检查是否需要重建
time_t get_file_mod_time(const char *filename);  // 获取文件修改时间
int execute_build_sequence(ParseResult *result, int *build_order, int order_count);  // 执行构建序列

#endif  // MINIMAKE_H 
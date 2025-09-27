#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_VARIABLES 100  //变量个数
#define MAX_VAR_NAME_LENGTH 32  //变量名称长度
#define MAX_VAR_VALUE_LENGTH 256  //变量值长度
#define MAX_EXPANDED_LENGTH 1024  //变量展开长度

// 变量结构体
typedef struct {
    char name[MAX_VAR_NAME_LENGTH];        // 变量名称
    char value[MAX_VAR_VALUE_LENGTH];      // 变量值
} Variable;

// 变量表结构体
typedef struct {
    Variable variables[MAX_VARIABLES];     // 变量数组
    int count;                             // 变量数量
} VariableTable;

// 初始化变量表
void init_variable_table(VariableTable *table) {
    table->count = 0;                      // 初始化计数器为0
}

// 设置或修改变量
void set_variable(VariableTable *table, const char *name, const char *value) {
    for (int i = 0; i < table->count; i++) {  // 遍历现有变量
        if (strcmp(table->variables[i].name, name) == 0) {  // 检查变量名是否已存在
            strncpy(table->variables[i].value, value, MAX_VAR_VALUE_LENGTH - 1);  // 覆盖现有值
            return;                         // 返回，不添加新变量
        }
    }
    
    if (table->count < MAX_VARIABLES) {     // 检查变量数量限制
        strncpy(table->variables[table->count].name, name, MAX_VAR_NAME_LENGTH - 1);  // 复制变量名
        strncpy(table->variables[table->count].value, value, MAX_VAR_VALUE_LENGTH - 1);  // 复制变量值
        table->count++;                     // 增加计数器
    }
}

// 获取变量值
const char *get_variable(const VariableTable *table, const char *name) {
    for (int i = 0; i < table->count; i++) {  // 遍历所有变量
        if (strcmp(table->variables[i].name, name) == 0) {  // 比较变量名
            return table->variables[i].value;  // 返回找到的变量值
        }
    }
    return NULL;                            // 变量未找到，返回NULL
}

// 解析变量定义行
int parse_variable_definition(const char *line, VariableTable *table) {
    char *eq_pos = strchr(line, '=');       // 查找等号位置
    if (eq_pos == NULL) {                   // 如果没有等号
        return 0;                           // 不是变量定义行
    }
    
    // 提取变量名
    char name[MAX_VAR_NAME_LENGTH];
    int name_len = eq_pos - line;           // 计算变量名长度
    if (name_len >= MAX_VAR_NAME_LENGTH) {   // 检查长度限制
        name_len = MAX_VAR_NAME_LENGTH - 1;
    }
    strncpy(name, line, name_len);          // 复制变量名
    name[name_len] = '\0';                  // 添加字符串结束符
    
    // 去除变量名空白
    char *start = name;
    while (isspace(*start)) start++;        // 跳过前导空白
    char *end = name + strlen(name) - 1;
    while (end > start && isspace(*end)) *end-- = '\0';  // 去除尾部空白
    
    // 提取变量值
    char value[MAX_VAR_VALUE_LENGTH];
    strncpy(value, eq_pos + 1, MAX_VAR_VALUE_LENGTH - 1);  // 复制等号后的内容
    value[MAX_VAR_VALUE_LENGTH - 1] = '\0';  // 确保结束符
    
    // 去除变量值空白
    start = value;
    while (isspace(*start)) start++;        // 跳过前导空白
    end = value + strlen(value) - 1;
    while (end > start && isspace(*end)) *end-- = '\0';  // 去除尾部空白
    
    set_variable(table, name, start);       // 设置或修改变量（若不存在，则加入新变量，若已存在，则修改原变量的值）
    return 1;                           
}

// 递归展开变量（支持嵌套引用）
int expand_variables(const VariableTable *table, char *output, const char *input, int max_len) {
    int output_len = 0;                     // 输出字符串长度
    int input_idx = 0;                      // 输入字符串索引
    
    while (input[input_idx] != '\0' && output_len < max_len - 1) {  // 遍历输入字符串
        if (input[input_idx] == '$' && (input[input_idx + 1] == '(' || input[input_idx + 1] == '{')) {  // 检测变量引用
            char var_name[MAX_VAR_NAME_LENGTH];  // 变量名缓冲区
            int var_name_len = 0;            // 变量名长度
            char end_char = (input[input_idx + 1] == '(') ? ')' : '}';  // 确定结束字符
            input_idx += 2;                  // 跳过"$("或"${"
            
            // 提取变量名
            while (input[input_idx] != '\0' && input[input_idx] != end_char && var_name_len < MAX_VAR_NAME_LENGTH - 1) {
                var_name[var_name_len++] = input[input_idx++];  // 复制字符到变量名缓冲区
            }
            var_name[var_name_len] = '\0';    // 添加字符串结束符
            
            if (input[input_idx] == end_char) {  // 确保语法正确
                input_idx++;                  // 跳过结束字符
                
                const char *var_value = get_variable(table, var_name);  // 获取变量值
                if (var_value != NULL) {      // 如果变量存在
                    char expanded_value[MAX_VAR_VALUE_LENGTH];  // 展开后的值缓冲区
                    if (expand_variables(table, expanded_value, var_value, sizeof(expanded_value))) {  // 递归展开嵌套变量
                        int len = strlen(expanded_value);  // 获取展开后长度
                        if (output_len + len < max_len - 1) {  // 检查缓冲区空间
                            strcpy(output + output_len, expanded_value);  // 复制到输出
                            output_len += len;              // 更新输出长度
                        }
                    }
                } else {
                    printf("Warning: Undefined variable '%s'\n", var_name);  // 输出未定义变量警告
                    // 静默忽略，不替换任何内容
                }
            }
        } else {
            output[output_len++] = input[input_idx++];  // 普通字符直接复制
        }
    }
    
    output[output_len] = '\0';                // 添加字符串结束符
    return 1;                                 // 返回成功
}

// 处理Makefile文件并提取变量
int process_makefile_variables(const char *filename, VariableTable *table) {
    FILE *file = fopen(filename, "r");        // 打开Makefile文件
    if (file == NULL) {                       // 如果打开失败
        printf("Error: Cannot open file '%s'\n", filename);  // 输出错误信息
        return 1;                             // 返回错误
    }
    
    char line[MAX_VAR_VALUE_LENGTH];           // 行缓冲区
    int line_number = 0;                      // 行号计数器
    
    while (fgets(line, sizeof(line), file) != NULL) {  // 逐行读取文件
        line_number++;                        // 增加行号
        line[strcspn(line, "\n")] = '\0';      // 去除换行符
        
        // 移除注释
        char *comment_start = strchr(line, '#');
        if (comment_start != NULL) {
            *comment_start = '\0';            // 截断注释部分
        }
        
        // 去除行首行尾空白
        char *start = line;
        while (isspace(*start)) start++;      // 跳过前导空白
        char *end = line + strlen(line) - 1;
        while (end > start && isspace(*end)) *end-- = '\0';  // 去除尾部空白
        
        if (start[0] == '\0') {               // 如果是空行
            continue;                         // 跳过
        }
        
        parse_variable_definition(start, table);  // 尝试解析变量定义
    }
    
    fclose(file);                             // 关闭文件
    return 0;                                 // 返回成功
}


// 测试变量展开功能

void expand_and_display_variables(const VariableTable *table) {
    for (int i = 0; i < table->count; i++) {
        char expanded_value[MAX_EXPANDED_LENGTH];
        if (expand_variables(table, expanded_value, table->variables[i].value, sizeof(expanded_value))) {
            printf("%s = %s", table->variables[i].name, table->variables[i].value);
            if (strcmp(table->variables[i].value, expanded_value) != 0) {
                printf(" → %s", expanded_value);  // 显示展开后的值
            }
            printf("\n");
        }
    }
}

void test_variable_expansion(const VariableTable *table, const char *test_input) {
    char expanded[MAX_EXPANDED_LENGTH];        // 展开结果缓冲区
    printf("Input: %s\n", test_input);         // 输出原始输入
    if (expand_variables(table, expanded, test_input, sizeof(expanded))) {  // 展开变量
        printf("Expanded: %s\n", expanded);    // 输出展开结果
    }
    printf("---\n");                           // 分隔线
}

int main(int argc, char *argv[]) {
    if (argc != 2) {                           // 检查参数数量
        printf("Usage: %s <makefile>\n", argv[0]);  // 输出用法信息
        return 1;
    }
    
    VariableTable table;                      // 创建变量表
    init_variable_table(&table);              // 初始化变量表
    
    if (process_makefile_variables(argv[1], &table) != 0) {  // 处理Makefile文件
        return 1;                         
    }
    
    // 输出所有变量
    printf("=== Variables ===\n");
    for (int i = 0; i < table.count; i++) {    // 遍历所有变量
        printf("%s = %s\n", table.variables[i].name, table.variables[i].value);  // 输出变量名和值
    }
    printf("\n");

     // 展开并显示所有变量
    expand_and_display_variables(&table);
    
    // 测试变量展开
    printf("=== Variable Expansion Tests ===\n");
    test_variable_expansion(&table, "$(CC) $(CFLAGS)");  // 测试基本变量展开
    test_variable_expansion(&table, "gcc -o app $(SRC)");  // 测试混合展开
    test_variable_expansion(&table, "PATH=$(HOME)/bin");  // 测试嵌套展开
    test_variable_expansion(&table, "Undefined: $(UNDEFINED)");  // 测试未定义变量
    
    return 0;                                 // 程序正常退出
}
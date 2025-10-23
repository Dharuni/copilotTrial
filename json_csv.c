// Demo: convert JSON array (list of objects) into CSV file.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <cjson/cjson.h>

// Function to escape CSV fields that contain commas, quotes, or newlines
char* escape_csv_field(const char* field) {
    if (!field) return strdup("");
    
    int needs_escape = 0;
    int has_quotes = 0;
    
    // Check if field needs escaping
    for (const char* p = field; *p; p++) {
        if (*p == ',' || *p == '\n' || *p == '\r') {
            needs_escape = 1;
        }
        if (*p == '"') {
            needs_escape = 1;
            has_quotes = 1;
        }
    }
    
    if (!needs_escape) {
        return strdup(field);
    }
    
    // Calculate required size
    int len = strlen(field);
    int extra_quotes = has_quotes ? len : 0; // Double existing quotes
    int total_size = len + extra_quotes + 3; // +2 for wrapping quotes, +1 for null
    
    char* escaped = malloc(total_size);
    if (!escaped) return NULL;
    
    char* dst = escaped;
    *dst++ = '"'; // Opening quote
    
    for (const char* src = field; *src; src++) {
        if (*src == '"') {
            *dst++ = '"'; // Double the quote
            *dst++ = '"';
        } else {
            *dst++ = *src;
        }
    }
    
    *dst++ = '"'; // Closing quote
    *dst = '\0';
    
    return escaped;
}

// Function to collect all unique keys from JSON array
char** collect_keys(cJSON* json_array, int* key_count) {
    *key_count = 0;
    if (!cJSON_IsArray(json_array)) return NULL;
    
    // First pass: count unique keys
    char** temp_keys = NULL;
    int temp_capacity = 0;
    
    cJSON* item = NULL;
    cJSON_ArrayForEach(item, json_array) {
        if (!cJSON_IsObject(item)) continue;
        
        cJSON* field = NULL;
        cJSON_ObjectForEach(field, item) {
            // Check if key already exists
            int found = 0;
            for (int i = 0; i < *key_count; i++) {
                if (strcmp(temp_keys[i], field->string) == 0) {
                    found = 1;
                    break;
                }
            }
            
            if (!found) {
                if (*key_count >= temp_capacity) {
                    temp_capacity = temp_capacity == 0 ? 10 : temp_capacity * 2;
                    temp_keys = realloc(temp_keys, temp_capacity * sizeof(char*));
                    if (!temp_keys) return NULL;
                }
                temp_keys[*key_count] = strdup(field->string);
                (*key_count)++;
            }
        }
    }
    
    return temp_keys;
}

// Main conversion function
int convert_json_to_csv(const char *json_str, const char *csv_path) {
    if (!json_str || !csv_path) {
        fprintf(stderr, "Error: NULL parameters provided\n");
        return -1;
    }
    
    // Parse JSON
    cJSON* json = cJSON_Parse(json_str);
    if (!json) {
        fprintf(stderr, "Error: Failed to parse JSON - %s\n", cJSON_GetErrorPtr());
        return -1;
    }
    
    if (!cJSON_IsArray(json)) {
        fprintf(stderr, "Error: JSON must be an array of objects\n");
        cJSON_Delete(json);
        return -1;
    }
    
    // Open CSV file for writing
    FILE* csv_file = fopen(csv_path, "w");
    if (!csv_file) {
        fprintf(stderr, "Error: Could not open file %s for writing\n", csv_path);
        cJSON_Delete(json);
        return -1;
    }
    
    // Collect all unique keys to form CSV header
    int key_count = 0;
    char** keys = collect_keys(json, &key_count);
    if (!keys || key_count == 0) {
        fprintf(stderr, "Error: No valid object fields found in JSON\n");
        fclose(csv_file);
        cJSON_Delete(json);
        return -1;
    }
    
    // Write CSV header
    for (int i = 0; i < key_count; i++) {
        char* escaped_key = escape_csv_field(keys[i]);
        if (escaped_key) {
            fprintf(csv_file, "%s", escaped_key);
            free(escaped_key);
        }
        if (i < key_count - 1) {
            fprintf(csv_file, ",");
        }
    }
    fprintf(csv_file, "\n");
    
    // Write data rows
    cJSON* item = NULL;
    cJSON_ArrayForEach(item, json) {
        if (!cJSON_IsObject(item)) continue;
        
        for (int i = 0; i < key_count; i++) {
            cJSON* field = cJSON_GetObjectItem(item, keys[i]);
            char* value_str = NULL;
            
            if (field) {
                if (cJSON_IsString(field)) {
                    value_str = strdup(cJSON_GetStringValue(field));
                } else if (cJSON_IsNumber(field)) {
                    double num = cJSON_GetNumberValue(field);
                    value_str = malloc(32);
                    if (value_str) {
                        if (num == (int)num) {
                            sprintf(value_str, "%d", (int)num);
                        } else {
                            sprintf(value_str, "%.6g", num);
                        }
                    }
                } else if (cJSON_IsBool(field)) {
                    value_str = strdup(cJSON_IsTrue(field) ? "true" : "false");
                } else if (cJSON_IsNull(field)) {
                    value_str = strdup("");
                } else {
                    // For arrays and objects, convert to string representation
                    char* json_string = cJSON_Print(field);
                    if (json_string) {
                        value_str = strdup(json_string);
                        free(json_string);
                    }
                }
            } else {
                value_str = strdup(""); // Field not present in this object
            }
            
            if (value_str) {
                char* escaped_value = escape_csv_field(value_str);
                if (escaped_value) {
                    fprintf(csv_file, "%s", escaped_value);
                    free(escaped_value);
                }
                free(value_str);
            }
            
            if (i < key_count - 1) {
                fprintf(csv_file, ",");
            }
        }
        fprintf(csv_file, "\n");
    }
    
    // Cleanup
    for (int i = 0; i < key_count; i++) {
        free(keys[i]);
    }
    free(keys);
    fclose(csv_file);
    cJSON_Delete(json);
    
    return 0; // Success
}
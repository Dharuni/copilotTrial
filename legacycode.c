#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <stdlib.h>

// =============================================================================
// SINGLE RESPONSIBILITY PRINCIPLE: Each struct/function has one clear purpose
// =============================================================================

// User data structure
typedef struct {
    int id;
    char* name;
    char* email;
} User;

// Email validation interface
typedef struct {
    bool (*validate)(const char* email);
} EmailValidator;

// Data parser interface
typedef struct {
    User* (*parse)(const char* data_string);
} DataParser;

// User formatter interface
typedef struct {
    char* (*format)(const User* user);
} UserFormatter;

// Data source interface
typedef struct {
    char* (*fetch_user_data)(int user_id);
} DataSource;

// =============================================================================
// IMPLEMENTATIONS
// =============================================================================

// Email validator implementation
bool validate_email_basic(const char* email) {
    if (!email) return false;
    return strstr(email, "@") != NULL && strlen(email) > 0;
}

EmailValidator* create_basic_email_validator() {
    EmailValidator* validator = malloc(sizeof(EmailValidator));
    if (validator) {
        validator->validate = validate_email_basic;
    }
    return validator;
}

// Data parser implementation
User* parse_user_data_csv(const char* data_string) {
    if (!data_string) return NULL;
    
    User* user = malloc(sizeof(User));
    if (!user) return NULL;
    
    // Initialize user
    user->id = 0;
    user->name = NULL;
    user->email = NULL;
    
    // Create working copy of data
    char* data_copy = malloc(strlen(data_string) + 1);
    if (!data_copy) {
        free(user);
        return NULL;
    }
    strcpy(data_copy, data_string);
    
    // Parse ID
    char* id_start = strstr(data_copy, "ID:");
    if (id_start) {
        user->id = atoi(id_start + 3);
    }
    
    // Parse NAME
    char* name_start = strstr(data_copy, "NAME:");
    if (name_start) {
        name_start += 5;
        char* name_end = strchr(name_start, ',');
        if (name_end) {
            int name_len = name_end - name_start;
            user->name = malloc(name_len + 1);
            if (user->name) {
                strncpy(user->name, name_start, name_len);
                user->name[name_len] = '\0';
            }
        } else {
            user->name = malloc(strlen(name_start) + 1);
            if (user->name) {
                strcpy(user->name, name_start);
            }
        }
    }
    
    // Parse EMAIL
    char* email_start = strstr(data_copy, "EMAIL:");
    if (email_start) {
        email_start += 6;
        char* email_end = strchr(email_start, ',');
        if (email_end) {
            int email_len = email_end - email_start;
            user->email = malloc(email_len + 1);
            if (user->email) {
                strncpy(user->email, email_start, email_len);
                user->email[email_len] = '\0';
            }
        } else {
            user->email = malloc(strlen(email_start) + 1);
            if (user->email) {
                strcpy(user->email, email_start);
            }
        }
    }
    
    free(data_copy);
    return user;
}

DataParser* create_csv_data_parser() {
    DataParser* parser = malloc(sizeof(DataParser));
    if (parser) {
        parser->parse = parse_user_data_csv;
    }
    return parser;
}

// User formatter implementation
char* format_user_standard(const User* user) {
    if (!user || !user->name || !user->email) {
        char* error = malloc(50);
        if (error) {
            strcpy(error, "Invalid user data");
        }
        return error;
    }
    
    int result_len = strlen(user->name) + strlen(user->email) + 20;
    char* result = malloc(result_len);
    if (result) {
        snprintf(result, result_len, "User: %s (%s)", user->name, user->email);
    }
    return result;
}

UserFormatter* create_standard_user_formatter() {
    UserFormatter* formatter = malloc(sizeof(UserFormatter));
    if (formatter) {
        formatter->format = format_user_standard;
    }
    return formatter;
}

// Data source implementation
char* fetch_mock_user_data(int user_id) {
    char* data = malloc(100);
    if (data) {
        snprintf(data, 100, "ID:%d,NAME:John Doe,EMAIL:john@example.com", user_id);
    }
    return data;
}

DataSource* create_mock_data_source() {
    DataSource* source = malloc(sizeof(DataSource));
    if (source) {
        source->fetch_user_data = fetch_mock_user_data;
    }
    return source;
}

// =============================================================================
// USER SERVICE: High-level orchestration following Dependency Inversion
// =============================================================================

typedef struct {
    DataSource* data_source;
    DataParser* parser;
    EmailValidator* validator;
    UserFormatter* formatter;
} UserService;

UserService* create_user_service(DataSource* data_source, 
                                DataParser* parser,
                                EmailValidator* validator,
                                UserFormatter* formatter) {
    UserService* service = malloc(sizeof(UserService));
    if (service) {
        service->data_source = data_source;
        service->parser = parser;
        service->validator = validator;
        service->formatter = formatter;
    }
    return service;
}

char* get_user_details(UserService* service, int user_id) {
    if (!service) return NULL;
    
    // Fetch raw data
    char* raw_data = service->data_source->fetch_user_data(user_id);
    if (!raw_data) {
        char* error = malloc(30);
        if (error) strcpy(error, "Failed to fetch user data");
        return error;
    }
    
    // Parse data
    User* user = service->parser->parse(raw_data);
    free(raw_data);
    
    if (!user) {
        char* error = malloc(30);
        if (error) strcpy(error, "Failed to parse user data");
        return error;
    }
    
    // Validate email
    if (!service->validator->validate(user->email)) {
        // Cleanup and return error
        free(user->name);
        free(user->email);
        free(user);
        
        char* error = malloc(30);
        if (error) strcpy(error, "Invalid email format");
        return error;
    }
    
    // Format result
    char* result = service->formatter->format(user);
    
    // Cleanup user
    free(user->name);
    free(user->email);
    free(user);
    
    return result;
}

// Cleanup functions
void destroy_user_service(UserService* service) {
    if (service) {
        free(service->data_source);
        free(service->parser);
        free(service->validator);
        free(service->formatter);
        free(service);
    }
}

// =============================================================================
// MAIN FUNCTION: Demonstrates dependency injection
// =============================================================================

int main() {
    // Create dependencies (Dependency Injection)
    DataSource* data_source = create_mock_data_source();
    DataParser* parser = create_csv_data_parser();
    EmailValidator* validator = create_basic_email_validator();
    UserFormatter* formatter = create_standard_user_formatter();
    
    // Create service with injected dependencies
    UserService* user_service = create_user_service(data_source, parser, validator, formatter);
    
    if (user_service) {
        char* user_details = get_user_details(user_service, 1);
        if (user_details) {
            printf("%s\n", user_details);
            free(user_details);
        }
        
        destroy_user_service(user_service);
    }
    
    return 0;
}
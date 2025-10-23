# SOLID Principles Refactoring Guide

## Table of Contents
1. [Introduction](#introduction)
2. [The SOLID Principles](#the-solid-principles)
3. [Code Smells to Watch For](#code-smells-to-watch-for)
4. [Refactoring Process](#refactoring-process)
5. [Before and After Example](#before-and-after-example)
6. [Best Practices](#best-practices)
7. [Common Pitfalls](#common-pitfalls)

## Introduction

SOLID is an acronym for five design principles intended to make software designs more understandable, flexible, and maintainable. This guide provides step-by-step instructions for refactoring legacy code using SOLID principles.

## The SOLID Principles

### 1. Single Responsibility Principle (SRP)
**Definition**: A class/function should have only one reason to change.

**Questions to Ask**:
- Does this function/class do more than one thing?
- If I need to change this code for different reasons, am I touching the same function?
- Can I describe what this function does without using "and" or "or"?

**Refactoring Steps**:
1. Identify multiple responsibilities within a single function/class
2. Extract each responsibility into separate functions/classes
3. Ensure each new function has a single, clear purpose
4. Use descriptive names that reflect the single responsibility

### 2. Open/Closed Principle (OCP)
**Definition**: Software entities should be open for extension but closed for modification.

**Questions to Ask**:
- Do I need to modify existing code to add new functionality?
- Are there switch statements or if-else chains that grow with new requirements?
- Can I add new behavior without changing existing code?

**Refactoring Steps**:
1. Identify areas where new functionality requires modifying existing code
2. Create abstractions (interfaces/function pointers in C)
3. Implement concrete implementations of these abstractions
4. Use dependency injection to allow easy extension

### 3. Liskov Substitution Principle (LSP)
**Definition**: Objects of a superclass should be replaceable with objects of its subclasses without breaking functionality.

**Questions to Ask**:
- Can I substitute any implementation with another without changing the client code?
- Do all implementations follow the same contract?
- Are there implementations that throw unexpected errors or have different behavior?

**Refactoring Steps**:
1. Define clear contracts/interfaces
2. Ensure all implementations follow the same contract
3. Remove implementation-specific requirements from client code
4. Test substitutability with different implementations

### 4. Interface Segregation Principle (ISP)
**Definition**: Clients should not be forced to depend on interfaces they do not use.

**Questions to Ask**:
- Are there large interfaces with many methods?
- Do clients use all methods of an interface?
- Are there methods that return "not implemented" or similar?

**Refactoring Steps**:
1. Identify large interfaces with multiple responsibilities
2. Split interfaces into smaller, focused ones
3. Create role-specific interfaces
4. Combine interfaces when needed using composition

### 5. Dependency Inversion Principle (DIP)
**Definition**: High-level modules should not depend on low-level modules. Both should depend on abstractions.

**Questions to Ask**:
- Do high-level functions directly create low-level objects?
- Are there hardcoded dependencies to specific implementations?
- Is it difficult to unit test because of dependencies?

**Refactoring Steps**:
1. Identify direct dependencies on concrete implementations
2. Create abstractions for these dependencies
3. Inject dependencies from the outside
4. Use factory functions or dependency injection containers

## Code Smells to Watch For

### 1. God Functions/Classes
- **Smell**: Functions that are very long (>50 lines) or classes with many methods
- **Solution**: Apply SRP by extracting smaller, focused functions/classes

### 2. Shotgun Surgery
- **Smell**: Making one conceptual change requires editing many files
- **Solution**: Group related functionality together

### 3. Feature Envy
- **Smell**: A function uses more methods/data from another class than its own
- **Solution**: Move the function to where the data is

### 4. Switch Statement Explosion
- **Smell**: Large switch statements that grow with new requirements
- **Solution**: Use polymorphism or function pointers with OCP

### 5. Hard Dependencies
- **Smell**: Direct instantiation of dependencies within functions
- **Solution**: Apply DIP with dependency injection

## Refactoring Process

### Phase 1: Analysis
1. **Identify Responsibilities**
   - List everything each function/class does
   - Group related responsibilities
   - Look for responsibilities that change for different reasons

2. **Map Dependencies**
   - Draw dependency diagrams
   - Identify circular dependencies
   - Note hard-coded dependencies

3. **Assess Testability**
   - Identify code that's hard to test
   - Note functions with side effects
   - Look for functions that do too much

### Phase 2: Design
1. **Create Abstractions**
   ```c
   // Before: Hard dependency
   void process_data() {
       FILE* file = fopen("data.txt", "r");
       // process file
   }
   
   // After: Abstraction
   typedef struct {
       char* (*read_data)(void);
   } DataReader;
   
   void process_data(DataReader* reader) {
       char* data = reader->read_data();
       // process data
   }
   ```

2. **Define Interfaces**
   ```c
   // Clear, focused interface
   typedef struct {
       bool (*validate)(const char* input);
   } Validator;
   
   // Implementation
   bool email_validate(const char* email) {
       return strstr(email, "@") != NULL;
   }
   ```

### Phase 3: Implementation
1. **Start with Leaf Dependencies**
   - Refactor functions with no dependencies first
   - Work your way up the dependency tree

2. **Extract Functions**
   ```c
   // Before: Multiple responsibilities
   char* getUserInfo(int id) {
       // fetch data
       // validate data
       // format data
       // return result
   }
   
   // After: Single responsibilities
   User* fetchUser(int id);
   bool validateUser(User* user);
   char* formatUser(User* user);
   ```

3. **Inject Dependencies**
   ```c
   // Before: Hard dependency
   void processOrder() {
       EmailService emailService;  // Hard dependency
       emailService.send("Order processed");
   }
   
   // After: Dependency injection
   void processOrder(EmailService* emailService) {
       emailService->send("Order processed");
   }
   ```

### Phase 4: Testing
1. **Unit Test Each Component**
   - Test each extracted function independently
   - Use mock dependencies for testing
   - Verify single responsibility

2. **Integration Testing**
   - Test component interactions
   - Verify substitutability (LSP)
   - Test with different implementations

## Before and After Example

### Before (Legacy Code)
```c
char* getUserDetails(int userId) {
    static char result[100];
    char data[100];
    sprintf(data, "ID:%d,NAME:John Doe,EMAIL:john@example.com", userId);
    
    // Multiple responsibilities in one function:
    // 1. Data fetching
    // 2. Data parsing  
    // 3. Data validation
    // 4. Data formatting
    
    char *name = strstr(data, "NAME:") + 5;
    char *email = strstr(data, "EMAIL:") + 6;
    
    if (!strstr(email, "@")) {
        return "Invalid email format";
    }
    
    sprintf(result, "User: %s (%s)", name, email);
    return result;
}
```

### After (SOLID Refactored)
```c
// SRP: Each structure has one responsibility
typedef struct { int id; char* name; char* email; } User;
typedef struct { bool (*validate)(const char*); } EmailValidator;
typedef struct { User* (*parse)(const char*); } DataParser;
typedef struct { char* (*format)(const User*); } UserFormatter;
typedef struct { char* (*fetch)(int); } DataSource;

// DIP: High-level service depends on abstractions
typedef struct {
    DataSource* dataSource;
    DataParser* parser;
    EmailValidator* validator;
    UserFormatter* formatter;
} UserService;

char* getUserDetails(UserService* service, int userId) {
    char* rawData = service->dataSource->fetch(userId);
    User* user = service->parser->parse(rawData);
    
    if (!service->validator->validate(user->email)) {
        return "Invalid email format";
    }
    
    return service->formatter->format(user);
}
```

## Best Practices

### 1. Start Small
- Refactor one function at a time
- Don't try to refactor everything at once
- Focus on the most problematic areas first

### 2. Write Tests First
- Create tests for existing behavior before refactoring
- Use tests to ensure refactoring doesn't break functionality
- Add new tests for new components

### 3. Use Meaningful Names
```c
// Bad
char* proc(int x);

// Good
char* formatUserDetails(int userId);
```

### 4. Keep Functions Small
- Aim for functions under 20 lines
- Each function should do one thing well
- Use descriptive function names

### 5. Prefer Composition over Inheritance
```c
// Composition approach
typedef struct {
    Logger* logger;
    Validator* validator;
    Formatter* formatter;
} UserService;
```

### 6. Use Dependency Injection
```c
// Inject dependencies rather than creating them
UserService* createUserService(Logger* logger, Validator* validator) {
    UserService* service = malloc(sizeof(UserService));
    service->logger = logger;
    service->validator = validator;
    return service;
}
```

## Common Pitfalls

### 1. Over-Engineering
- **Problem**: Creating too many abstractions
- **Solution**: Start simple, add abstractions when you need them

### 2. Premature Optimization
- **Problem**: Focusing on performance over design
- **Solution**: Make it work, then make it fast

### 3. Not Testing During Refactoring
- **Problem**: Breaking functionality without knowing
- **Solution**: Test after each small change

### 4. Ignoring Memory Management
- **Problem**: Memory leaks in refactored C code
- **Solution**: Always pair malloc with free, use proper cleanup functions

### 5. Making Interfaces Too Generic
- **Problem**: Interfaces that are too broad
- **Solution**: Keep interfaces focused and role-specific

## Refactoring Checklist

### Before Starting
- [ ] Do I have tests for the existing functionality?
- [ ] Do I understand what the current code does?
- [ ] Have I identified all the responsibilities?
- [ ] Do I have a clear refactoring plan?

### During Refactoring
- [ ] Am I making one change at a time?
- [ ] Are my tests still passing?
- [ ] Am I following SOLID principles?
- [ ] Are my function names descriptive?

### After Refactoring
- [ ] Do all tests pass?
- [ ] Is each function/class focused on one responsibility?
- [ ] Can I easily extend the code without modification?
- [ ] Are dependencies injected rather than hard-coded?
- [ ] Is the code more readable and maintainable?

## Conclusion

Refactoring using SOLID principles is an iterative process. Don't try to make everything perfect in one go. Focus on making incremental improvements that make the code more maintainable, testable, and flexible. Remember that good design emerges through continuous refactoring and improvement.

The key is to start with small, focused changes and gradually build up to a more robust architecture. Each principle reinforces the others, creating a synergistic effect that results in much better code quality.
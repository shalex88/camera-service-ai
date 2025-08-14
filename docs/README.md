# Camera Control Service - Documentation

This directory contains comprehensive UML documentation for the Camera Control Service project, created using PlantUML.

## Architecture Overview

The Camera Control Service is a C++20 application designed for embedded Linux devices that provides remote camera control via gRPC interface.

## UML Diagrams

### 1. System Architecture (`system_architecture.puml`)
- **Purpose**: High-level overview of the entire system
- **Shows**: Client applications, service layers, network infrastructure, and camera hardware
- **Key Components**: gRPC Server, Core Service, Communication Layer, Status Monitoring

### 2. Class Diagram (`class_diagram.puml`)
- **Purpose**: Detailed class relationships and structure
- **Shows**: All major classes with their attributes, methods, and relationships
- **Key Classes**: GrpcServer, CameraService, CameraController, StatusPoller, Config

### 3. Sequence Diagram (`sequence_diagram.puml`)
- **Purpose**: Interaction flow for typical operations
- **Shows**: SetZoom operation flow and background status polling
- **Key Flows**: Request validation, camera communication, error handling

### 4. Deployment Diagram (`deployment_diagram.puml`)
- **Purpose**: Physical deployment and network architecture
- **Shows**: Embedded device, network infrastructure, camera hardware, client workstations
- **Key Details**: Network protocols, ports, IP addresses

### 5. Component Diagram (`component_diagram.puml`)
- **Purpose**: Internal component architecture and data flow
- **Shows**: Layered architecture with presentation, business logic, and infrastructure layers
- **Key Interfaces**: gRPC API, Camera Protocol, File System

## Key Architectural Principles

### 1. **Layered Architecture**
- **Presentation Layer**: gRPC service implementation
- **Business Logic Layer**: Core camera service and status monitoring
- **Infrastructure Layer**: Communication, configuration, and logging

### 2. **Separation of Concerns**
- **GrpcServer**: Protocol handling and API exposure
- **CameraService**: Business logic and validation
- **CameraController**: Hardware communication
- **StatusPoller**: Background monitoring

### 3. **Error Handling Strategy**
- Comprehensive error codes for different failure scenarios
- Graceful degradation during network failures
- Automatic reconnection and recovery

### 4. **Performance Considerations**
- Caching for frequently accessed values
- Asynchronous status polling (5-second intervals)
- Thread-safe operations with proper synchronization

### 5. **Configuration Management**
- Centralized configuration via JSON files
- Environment-specific settings
- Runtime configuration updates

## Technical Requirements Met

- **C++20 Standard**: Modern C++ features and best practices
- **gRPC Integration**: Complete protocol buffer definitions
- **vcpkg Dependencies**: Automatic dependency management
- **Thread Safety**: Proper synchronization primitives
- **Logging**: Comprehensive spdlog integration
- **Testing Ready**: Structure supports unit and integration testing

## Viewing the Diagrams

To view these PlantUML diagrams:

1. **Online**: Use [PlantText](http://www.planttext.com/) or [PlantUML Online Server](http://www.plantuml.com/plantuml/uml/)
2. **VS Code**: Install the "PlantUML" extension
3. **Local**: Install PlantUML and Java, then generate PNG/SVG files

### Example Command:
```bash
plantuml -tpng docs/*.puml
```

## Related Documentation

- [README.md](../README.md) - Project overview and setup instructions
- [PRD](../tasks/prd-camera-control-service.md) - Product requirements document
- [Tasks](../tasks/tasks-prd-camera-control-service.md) - Implementation task breakdown

## Implementation Status

These diagrams represent the target architecture. Implementation is tracked in the tasks document with the following major phases:

1. ✅ Build Environment Setup
2. ✅ gRPC Protocol Interface Definition
3. 🔄 Camera Communication Layer (In Progress)
4. ⏳ Core Camera Service Logic
5. ⏳ gRPC Server Implementation
6. ⏳ Status Polling System
7. ⏳ Logging and Error Handling
8. ⏳ Integration Testing

---

*Generated for Camera Control Service v1.0.0*

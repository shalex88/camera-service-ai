# Follows C++ guidelines
# Proto directory CMakeLists.txt for protobuf code generation

# Generate C++ code from protobuf definitions
set(PROTO_FILES
    camera_service.proto
)

# Create directory for generated files
set(PROTO_GENERATED_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../src/proto)
file(MAKE_DIRECTORY ${PROTO_GENERATED_DIR})

# Generate protobuf and gRPC C++ files
foreach(PROTO_FILE ${PROTO_FILES})
    get_filename_component(PROTO_NAME ${PROTO_FILE} NAME_WE)

    set(PROTO_SRC ${CMAKE_CURRENT_SOURCE_DIR}/${PROTO_FILE})
    set(PROTO_GENERATED_SOURCES
        ${PROTO_GENERATED_DIR}/${PROTO_NAME}.pb.cc
        ${PROTO_GENERATED_DIR}/${PROTO_NAME}.pb.h
        ${PROTO_GENERATED_DIR}/${PROTO_NAME}.grpc.pb.cc
        ${PROTO_GENERATED_DIR}/${PROTO_NAME}.grpc.pb.h
    )

    # Custom command to generate protobuf files
    add_custom_command(
        OUTPUT ${PROTO_GENERATED_SOURCES}
        COMMAND protobuf::protoc
        ARGS --cpp_out=${PROTO_GENERATED_DIR}
             --grpc_out=${PROTO_GENERATED_DIR}
             --plugin=protoc-gen-grpc=$<TARGET_FILE:gRPC::grpc_cpp_plugin>
             --proto_path=${CMAKE_CURRENT_SOURCE_DIR}
             ${PROTO_SRC}
        DEPENDS ${PROTO_SRC}
        COMMENT "Generating C++ code from ${PROTO_FILE}"
        VERBATIM
    )

    # Create a target for the generated files
    add_custom_target(${PROTO_NAME}_proto_gen
        DEPENDS ${PROTO_GENERATED_SOURCES}
    )

    # Create a library with the generated sources
    add_library(${PROTO_NAME}_proto STATIC
        ${PROTO_GENERATED_SOURCES}
    )

    # Add dependency on code generation
    add_dependencies(${PROTO_NAME}_proto ${PROTO_NAME}_proto_gen)

    # Link required libraries
    target_link_libraries(${PROTO_NAME}_proto
        protobuf::libprotobuf
        gRPC::grpc++
    )

    # Include directories
    target_include_directories(${PROTO_NAME}_proto PUBLIC
        ${PROTO_GENERATED_DIR}/..
    )

    # Set properties for C++20 compliance
    set_target_properties(${PROTO_NAME}_proto PROPERTIES
        CXX_STANDARD 20
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
    )
endforeach()

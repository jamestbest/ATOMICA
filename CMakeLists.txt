cmake_minimum_required(VERSION 4.2.2)
project(ATOMICA C)

set(CMAKE_C_STANDARD 99)

include_directories(
    .
)

add_compile_options(-g)

#add_link_options(-fsanitize=address)
#add_compile_options(-fsanitize=address)

#add_link_options(-fsanitize=undefined)
#add_compile_options(-fsanitize=undefined)

#add_link_options(-fsanitize=thread)
#add_compile_options(-fsanitize=thread)

add_executable(ATOMICA main.c
        Lexer/Token.c
        Lexer/Token.h
        Lexer/Lexer.c
        Lexer/Lexer.h
        Shared/Array.c
        Shared/Array.h
        Parser/Parser.c
        Parser/Parser.h
        Shared/Math.h
        Parser/Parserr/Parserr.c
        Parser/Parserr/Parserr.h
        Parser/Shunt/ShuntingYard.c
        Parser/Shunt/ShuntingYard.h
        Parser/SharedParsing.h
        Shared/String.c
        Shared/String.h
        Parser/Node.c
        Parser/Node.h
        Error.h
        Error.c
        Parser/TLSCollection/TLSPass.c
        Parser/TLSCollection/TLSPass.h
        Gluon/Jobs/Job.c
        Gluon/Jobs/Job.h
        Shared/QueueBlocking.c
        Shared/QueueBlocking.h
        Shared/ArrayG.c
        Shared/ArrayG.h
        Gluon/Gluon.c
        Gluon/Gluon.h
        Shared/Buffer.c
        Shared/Buffer.h
        Logger/Logger.c
        Logger/Logger.h
        Gluon/File/File.c
        Gluon/File/File.h
        Lexer/TokenSource.c
        Lexer/TokenSource.h
        Hadron/Hadron.c
        Hadron/Hadron.h
        Hadron/Scope/GlobalScope.c
        Hadron/Scope/GlobalScope.h
        Gluon/File/FileID.h
        Shared/ArrayBucket.h
        Shared/ArrayBucketG.h
        Shared/HashDict.c
        Shared/HashDict.h
        Parser/StringInterner.c
        Parser/StringInterner.h
        Hadron/Scope/LocalScope.c
        Hadron/Scope/LocalScope.h
        Hadron/Scope/Scope.c
        Hadron/Scope/Scope.h
        Gluon/Worker/Worker.h
)


add_executable(EXAMPLES_300
        atom_examples/300_global_static_scope/Lexer.c
        atom_examples/300_global_static_scope/Parser.c
        atom_examples/300_global_static_scope/main.c
)
add_executable(context_test Gluon/Jobs/ContextTest.c Gluon/Jobs/ContextTest.h)

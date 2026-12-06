// Generated from src/diagnostics/DiagnosticRegistry.py by scripts; edit the Python source of truth or this table together.
#include "DiagnosticRegistry.h"

#include <typeindex>
#include <unordered_map>

#include "exceptions/AllExceptions.h"

namespace falx::diagnostics {

namespace {

struct Entry {
    std::type_index type;
    DiagnosticDefinition definition;
};

const std::vector<Entry>& entries() {
    static const std::vector<Entry> table = {
        {std::type_index(typeid(FalxThrowable)), DiagnosticDefinition{
            DiagnosticCode::THROWN_EXCEPTION, DiagnosticSeverity::ERROR, "FalxThrowable", "uncaught exception",
            {"Handle the exception when exception handling is available, or avoid the failing operation."},
            {"This exception was explicitly thrown by the Falx program."}}},
        {std::type_index(typeid(UndefinedVariableException)), DiagnosticDefinition{
            DiagnosticCode::UNDEFINED_VARIABLE, DiagnosticSeverity::ERROR, "UndefinedVariableException", "undefined variable",
            {"Check that the variable has been declared before it is used.", "Check that the variable name is spelled correctly."},
            {"Variables must be declared using `let` or `const` before they can be used."}}},
        {std::type_index(typeid(DivisionByZeroException)), DiagnosticDefinition{
            DiagnosticCode::DIVISION_BY_ZERO, DiagnosticSeverity::ERROR, "DivisionByZeroException", "division by zero",
            {"Check the value being used as the divisor.", "Make sure the divisor cannot evaluate to zero before performing the division."},
            {"Division by zero is not a valid operation in Falx."}}},
        {std::type_index(typeid(ReturnOutsideFunctionException)), DiagnosticDefinition{
            DiagnosticCode::RETURN_OUTSIDE_FUNCTION, DiagnosticSeverity::ERROR, "ReturnOutsideFunctionException", "return outside function",
            {"Move the `return` statement inside a function declaration."},
            {"The `return` statement can only be used while executing a function."}}},
        {std::type_index(typeid(ContinueOutsideLoopException)), DiagnosticDefinition{
            DiagnosticCode::CONTINUE_OUTSIDE_LOOP, DiagnosticSeverity::ERROR, "ContinueOutsideLoopException", "continue outside loop",
            {"Move the `continue` statement inside a loop."},
            {"The `continue` statement can only be used inside a loop."}}},
        {std::type_index(typeid(BreakOutsideLoopException)), DiagnosticDefinition{
            DiagnosticCode::BREAK_OUTSIDE_LOOP, DiagnosticSeverity::ERROR, "BreakOutsideLoopException", "break outside loop",
            {"Move the `break` statement inside a loop."},
            {"The `break` statement can only be used inside a loop."}}},
        {std::type_index(typeid(InvalidAssignmentTargetException)), DiagnosticDefinition{
            DiagnosticCode::INVALID_ASSIGNMENT_TARGET, DiagnosticSeverity::ERROR, "InvalidAssignmentTargetException", "invalid assignment target",
            {"Check that the left-hand side of the assignment is a valid assignment target."},
            {"Only assignable variables, properties, and other supported targets can appear on the left-hand side of an assignment."}}},
        {std::type_index(typeid(UnexpectedTokenException)), DiagnosticDefinition{
            DiagnosticCode::UNEXPECTED_TOKEN, DiagnosticSeverity::ERROR, "UnexpectedTokenException", "unexpected token",
            {"Check the surrounding syntax for a missing, extra, or incorrectly placed token.", "Check that the statement follows the expected Falx syntax."},
            {}}},
        {std::type_index(typeid(InvalidCharacterException)), DiagnosticDefinition{
            DiagnosticCode::INVALID_CHARACTER, DiagnosticSeverity::ERROR, "InvalidCharacterException", "invalid character",
            {"Remove the invalid character or replace it with a valid Falx character.", "Check that the character is not the result of a typing or encoding error."},
            {"The lexer encountered a character that is not valid in the current context."}}},
        {std::type_index(typeid(UnterminatedStringException)), DiagnosticDefinition{
            DiagnosticCode::UNTERMINATED_STRING, DiagnosticSeverity::ERROR, "UnterminatedStringException", "unterminated string",
            {"Add the missing closing quote to the string.", "Check that an escaped quote has not been unintentionally used or omitted."},
            {"String literals must begin and end with matching quotation marks."}}},
        {std::type_index(typeid(InvalidEscapeSequenceException)), DiagnosticDefinition{
            DiagnosticCode::INVALID_ESCAPE_SEQUENCE, DiagnosticSeverity::ERROR, "InvalidEscapeSequenceException", "invalid escape sequence",
            {"Replace the invalid escape sequence with a supported escape sequence."},
            {"Supported escape sequences include `\\n`, `\\t`, `\\r`, `\\f`, `\\b`, `\\\"`, and `\\\\`."}}},
        {std::type_index(typeid(AssignToConstantException)), DiagnosticDefinition{
            DiagnosticCode::ASSIGN_TO_CONSTANT, DiagnosticSeverity::ERROR, "AssignToConstantException", "assign to constant",
            {"Remove the assignment or declare the variable using `let` if its value needs to change."},
            {"Variables declared using `const` cannot be assigned a new value after declaration."}}},
        {std::type_index(typeid(VariableAlreadyExistsException)), DiagnosticDefinition{
            DiagnosticCode::VARIABLE_ALREADY_EXISTS, DiagnosticSeverity::ERROR, "VariableAlreadyExistsException", "variable already exists",
            {"Choose a different variable name or assign a new value to the existing variable.", "If you are assigning to an existing variable, remove `let` or `const` from the declaration."},
            {"A variable cannot be declared more than once in the same environment."}}},
        {std::type_index(typeid(FunctionAlreadyExistsException)), DiagnosticDefinition{
            DiagnosticCode::FUNCTION_ALREADY_EXISTS, DiagnosticSeverity::ERROR, "FunctionAlreadyExistsException", "function already exists",
            {"Choose a different function name than the one you are assigning to."},
            {"A function cannot be declared more than once in the same environment.", "A function is immutable, so you must declare a new function instead of assigning a new value."}}},
        {std::type_index(typeid(CannotMultiplyByValueException)), DiagnosticDefinition{
            DiagnosticCode::CANNOT_MULTIPLY_BY, DiagnosticSeverity::ERROR, "CannotMultiplyByValueException", "cannot multiply by value",
            {"Check that both operands support multiplication with each other."},
            {"The `*` operator only supports combinations of data types that define multiplication."}}},
        {std::type_index(typeid(CannotDivideByValueException)), DiagnosticDefinition{
            DiagnosticCode::CANNOT_DIVIDE_BY, DiagnosticSeverity::ERROR, "CannotDivideByValueException", "cannot divide by value",
            {"Check that both operands support division with each other.", "If the divisor is valid but evaluates to zero, check for a division-by-zero error instead."},
            {"The `/` operator only supports combinations of data types that define division."}}},
        {std::type_index(typeid(CannotAddWithValueException)), DiagnosticDefinition{
            DiagnosticCode::CANNOT_ADD_WITH_VALUE, DiagnosticSeverity::ERROR, "CannotAddWithValueException", "cannot add with value",
            {"Check that both operands support addition with each other."},
            {"The `+` operator only supports combinations of data types that define addition."}}},
        {std::type_index(typeid(CannotModWithValueException)), DiagnosticDefinition{
            DiagnosticCode::CANNOT_MOD_WITH_VALUE, DiagnosticSeverity::ERROR, "CannotModWithValueException", "cannot mod with value",
            {"Check that both operands support the modulus operation."},
            {"The `%` operator only supports combinations of data types that define modulus."}}},
        {std::type_index(typeid(CannotCompareToException)), DiagnosticDefinition{
            DiagnosticCode::CANNOT_COMPARE_TO, DiagnosticSeverity::ERROR, "CannotCompareToException", "cannot compare to",
            {"Check that the values being compared support the selected comparison operator."},
            {"Comparison operators can only be used with values that support comparison."}}},
        {std::type_index(typeid(CannotConvertToTypeException)), DiagnosticDefinition{
            DiagnosticCode::CANNOT_CONVERT_TO_TYPE, DiagnosticSeverity::ERROR, "CannotConvertToTypeException", "cannot convert to type",
            {"Check that the value can be converted to the requested type.", "Use a type conversion that is supported by the value and target type."},
            {"Not every data type can be converted to every other data type.", "Type conversion is only supported where Falx defines a valid conversion."}}},
        {std::type_index(typeid(CannotAccessPropertyException)), DiagnosticDefinition{
            DiagnosticCode::CANNOT_ACCESS_PROPERTY, DiagnosticSeverity::ERROR, "CannotAccessPropertyException", "cannot access property",
            {"Check that the property exists on the value being accessed.", "Check that the value supports property access."},
            {"A property can only be accessed when the object's type provides that property."}}},
        {std::type_index(typeid(ObjectIsNotIndexableException)), DiagnosticDefinition{
            DiagnosticCode::OBJECT_IS_NOT_INDEXABLE, DiagnosticSeverity::ERROR, "ObjectIsNotIndexableException", "object is not indexable",
            {"Check that the value supports indexing with `[]`."},
            {"Only indexable values can be accessed using an index."}}},
        {std::type_index(typeid(CannotSetPropertyException)), DiagnosticDefinition{
            DiagnosticCode::CANNOT_SET_PROPERTY, DiagnosticSeverity::ERROR, "CannotSetPropertyException", "cannot set property",
            {"Check that the property exists and can be modified.", "Check that the value allows the property to be changed."},
            {"A property cannot be assigned when it does not exist or is not modifiable."}}},
        {std::type_index(typeid(CannotEvaluateValueException)), DiagnosticDefinition{
            DiagnosticCode::CANNOT_EVALUATE_VALUE, DiagnosticSeverity::ERROR, "CannotEvaluateValueException", "cannot evaluate value",
            {"Check that the operator is valid for the values being evaluated.", "Check that the expression uses a supported operator."},
            {"Falx supports arithmetic operators such as `+`, `-`, `*`, `/`, and `%`.", "Falx also supports comparison operators such as `>`, `>=`, `<`, `<=`, `==`, and `!=`."}}},
        {std::type_index(typeid(IndexInvalidException)), DiagnosticDefinition{
            DiagnosticCode::INVALID_INDEX, DiagnosticSeverity::ERROR, "IndexInvalidException", "invalid index",
            {"Check that the index is valid for the value being accessed."},
            {"An index must be valid for the type and size of the value being indexed."}}},
        {std::type_index(typeid(ArrayIndexInvalidException)), DiagnosticDefinition{
            DiagnosticCode::ARRAY_INVALID_INDEX, DiagnosticSeverity::ERROR, "ArrayIndexInvalidException", "invalid index on array",
            {"Check that the index is within the valid range of the array."},
            {"An array index must refer to an element that exists within the array."}}},
        {std::type_index(typeid(MapIndexInvalidException)), DiagnosticDefinition{
            DiagnosticCode::MAP_INVALID_INDEX, DiagnosticSeverity::ERROR, "MapIndexInvalidException", "invalid index on map",
            {"Check that the index/key is within the valid range or keyset of the map."},
            {"A map index must refer to an element that exists within the map"}}},
        {std::type_index(typeid(StringIndexInvalidException)), DiagnosticDefinition{
            DiagnosticCode::STRING_INVALID_INDEX, DiagnosticSeverity::ERROR, "StringIndexInvalidException", "invalid index on string",
            {"Check that the index is within the valid range of the string."},
            {"A string index must refer to a character that exists within the string."}}},
        {std::type_index(typeid(CannotMinusFromValueException)), DiagnosticDefinition{
            DiagnosticCode::CANNOT_MINUS_FROM_VALUE, DiagnosticSeverity::ERROR, "CannotMinusFromValueException", "cannot subtract from value",
            {"Check that the operands support subtraction with each other."},
            {"The `-` operator only supports combinations of data types that define subtraction."}}},
        {std::type_index(typeid(ObjectNotCallableException)), DiagnosticDefinition{
            DiagnosticCode::OBJECT_NOT_CALLABLE, DiagnosticSeverity::ERROR, "ObjectNotCallableException", "object not callable",
            {"Check that the value you are trying to call is a function or another callable value."},
            {"Only callable values can be followed by a function call."}}},
        {std::type_index(typeid(InvalidArgumentCountException)), DiagnosticDefinition{
            DiagnosticCode::INVALID_ARGUMENT_COUNT, DiagnosticSeverity::ERROR, "InvalidArgumentCountException", "invalid argument count",
            {"Check the function declaration and provide the expected number of arguments."},
            {"A function call must provide the number of arguments required by the function."}}},
        {std::type_index(typeid(DuplicateParameterException)), DiagnosticDefinition{
            DiagnosticCode::DUPLICATE_PARAMETER, DiagnosticSeverity::ERROR, "DuplicateParameterException", "duplicate parameter",
            {"Rename or remove the duplicate parameter from the function declaration."},
            {"Each parameter in a function declaration must have a unique name."}}},
        {std::type_index(typeid(InvalidIndexTypeException)), DiagnosticDefinition{
            DiagnosticCode::INVALID_INDEX_TYPE, DiagnosticSeverity::ERROR, "InvalidIndexTypeException", "invalid index type",
            {"Use an index with a type supported by the value being indexed."},
            {"The type of an index must be compatible with the type of value being indexed."}}},
        {std::type_index(typeid(ModuleNotFoundException)), DiagnosticDefinition{
            DiagnosticCode::MODULE_NOT_FOUND, DiagnosticSeverity::ERROR, "ModuleNotFoundException", "module not found",
            {"Check that the module name is spelled correctly and that the module exists in the expected module path."},
            {"Falx searches for modules relative to the current project or module path."}}},
        {std::type_index(typeid(RecursionDepthExceededException)), DiagnosticDefinition{
            DiagnosticCode::RECURSION_DEPTH_EXCEEDED, DiagnosticSeverity::ERROR, "RecursionDepthExceededException", "recursion depth exceeded",
            {"Reduce the depth of recursive calls or restructure the code to avoid excessive recursion."},
            {"Falx limits the maximum recursion depth to prevent excessive stack growth."}}},
        {std::type_index(typeid(CircularModuleDependencyException)), DiagnosticDefinition{
            DiagnosticCode::CIRCULAR_MODULE_DEPENDENCY, DiagnosticSeverity::ERROR, "CircularModuleDependencyException", "circular module dependency detected",
            {"Remove the circular dependency between these modules."},
            {"A module cannot be loaded while it is already being loaded."}}},
        {std::type_index(typeid(ObjectNotIterableException)), DiagnosticDefinition{
            DiagnosticCode::OBJECT_NOT_ITERABLE, DiagnosticSeverity::ERROR, "ObjectNotIterableException", "object not iterable",
            {"Check that the value you are trying to iterate over is an iterable type."},
            {"Only iterable values can be used in iteration."}}},
        {std::type_index(typeid(UnexpectedTypeException)), DiagnosticDefinition{
            DiagnosticCode::UNEXPECTED_TYPE, DiagnosticSeverity::ERROR, "UnexpectedTypeException", "unexpected type",
            {"Check that the value has the expected type and that the expression evaluates to the intended value."},
            {"This operation requires a value of a specific type."}}},
        {std::type_index(typeid(AssertionFailedException)), DiagnosticDefinition{
            DiagnosticCode::ASSERTION_FAILED, DiagnosticSeverity::ERROR, "AssertionFailedException", "assertion failed",
            {"Check the condition passed to assert and make sure it evaluates to true."},
            {"An assertion fails when its condition evaluates to false."}}},
        {std::type_index(typeid(UnexpectedEndOfInputException)), DiagnosticDefinition{
            DiagnosticCode::UNEXPECTED_END_OF_INPUT, DiagnosticSeverity::ERROR, "UnexpectedEndOfInputException", "unexpected end of input",
            {"Check for a missing closing delimiter such as `}`, `)`, or `]`.", "Check that the statement or expression is complete before the file ends."},
            {"The parser reached the end of the input while still expecting more tokens.", "This usually means a block, group, or expression was opened but never closed."}}},
        {std::type_index(typeid(FalxRuntimeException)), DiagnosticDefinition{
            DiagnosticCode::INVALID_OPERATION, DiagnosticSeverity::ERROR, "FalxRuntimeException", "runtime error",
            {"Check the values and types involved in the expression that caused this error."},
            {"An unexpected error occurred during execution."}}},
        {std::type_index(typeid(MissingFilenameException)), DiagnosticDefinition{
            DiagnosticCode::MISSING_FILENAME, DiagnosticSeverity::ERROR, "MissingFilenameException", "missing filename",
            {"Provide a path to a `.flx` file after the flag.", "Example: `falx run main.flx`"},
            {"The `--file`, `-f`, and `run` flags require a filename argument."}}},
        {std::type_index(typeid(InvalidFileTypeException)), DiagnosticDefinition{
            DiagnosticCode::INVALID_FILE_TYPE, DiagnosticSeverity::ERROR, "InvalidFileTypeException", "invalid file type",
            {"Make sure the file has a `.flx` extension.", "Example: `falx run main.flx`"},
            {"Falx can only execute files with the `.flx` extension."}}},
        {std::type_index(typeid(InvalidDefaultValueCreationException)), DiagnosticDefinition{
            DiagnosticCode::INVALID_DEFAULT_CREATION, DiagnosticSeverity::ERROR, "InvalidDefaultValueCreationException", "invalid default value",
            {"Remove the non default value/s after parameters with default values."},
            {"You cannot have a required parameter after an optional parameter."}}},
        {std::type_index(typeid(ImmutableValueException)), DiagnosticDefinition{
            DiagnosticCode::IMMUTABLE_VALUE, DiagnosticSeverity::ERROR, "ImmutableValueException", "immutable value",
            {"Create a new value instead of modifying the existing one.", "Use an array if the contents need to change after creation."},
            {"Some data types like tuples are immutable so their elements cannot be assigned, added or removed once it has been created."}}},
        {std::type_index(typeid(DestructureCountException)), DiagnosticDefinition{
            DiagnosticCode::DESTRUCTURE_COUNT_MISMATCH, DiagnosticSeverity::ERROR, "DestructureCountException", "destructuring count mismatch",
            {"Use exactly one variable for each element in the tuple.", "Check the size of the tuple with `.size` if it is not known ahead of time."},
            {"Destructuring a tuple does not truncate values, so the counts must match."}}},
        {std::type_index(typeid(CannotInvertValueException)), DiagnosticDefinition{
            DiagnosticCode::CANNOT_INVERT_VALUE, DiagnosticSeverity::ERROR, "CannotInvertValueException", "cannot invert value",
            {"Check that the type of the value you are inverting can be inverted"},
            {}}},
        {std::type_index(typeid(ExpectedValueException)), DiagnosticDefinition{
            DiagnosticCode::EXPECTED_VALUE, DiagnosticSeverity::ERROR, "ExpectedValueException", "expected value",
            {"Check that you are supplying the correct arguments"},
            {}}},
        {std::type_index(typeid(CannotHashObjectException)), DiagnosticDefinition{
            DiagnosticCode::CANNOT_HASH_OBJECT, DiagnosticSeverity::ERROR, "CannotHashObjectException", "cannot hash object",
            {"Make sure you are not using a mutable object as a key"},
            {}}},
        {std::type_index(typeid(FileNotFoundException)), DiagnosticDefinition{
            DiagnosticCode::FILE_NOT_FOUND, DiagnosticSeverity::ERROR, "FileNotFoundException", "file not found",
            {"Check that the file path is correct and that the file exists.", "Check that the file has not been moved, renamed, or deleted."},
            {"The requested file or path does not exist."}}},
        {std::type_index(typeid(PermissionDeniedException)), DiagnosticDefinition{
            DiagnosticCode::PERMISSION_DENIED, DiagnosticSeverity::ERROR, "PermissionDeniedException", "permission denied",
            {"Check that you have permission to access the file or directory.", "Check that the file is not restricted by the operating system or another security mechanism."},
            {"The operating system denied access to the requested file or directory."}}},
        {std::type_index(typeid(FileAlreadyExistsException)), DiagnosticDefinition{
            DiagnosticCode::FILE_ALREADY_EXISTS, DiagnosticSeverity::ERROR, "FileAlreadyExistsException", "file already exists",
            {"Choose a different file path or use an operation that allows an existing file to be replaced."},
            {"The requested operation requires a file to not exist, but a file already exists at that path."}}},
        {std::type_index(typeid(NotAFileException)), DiagnosticDefinition{
            DiagnosticCode::NOT_A_FILE, DiagnosticSeverity::ERROR, "NotAFileException", "path is not a file",
            {"Check that the path refers to a file rather than a directory or another type of filesystem entry."},
            {"The specified path exists, but it does not refer to a regular file."}}},
        {std::type_index(typeid(NotADirectoryException)), DiagnosticDefinition{
            DiagnosticCode::NOT_A_DIRECTORY, DiagnosticSeverity::ERROR, "NotADirectoryException", "path is not a directory",
            {"Check that the path refers to a directory.", "Check that the path has not been replaced by a file or another filesystem entry."},
            {"The specified path exists, but it does not refer to a directory."}}},
        {std::type_index(typeid(InvalidPathException)), DiagnosticDefinition{
            DiagnosticCode::INVALID_PATH, DiagnosticSeverity::ERROR, "InvalidPathException", "invalid file path",
            {"Check that the file path is correctly formatted and contains only valid path components.", "Check for invalid characters or malformed path syntax."},
            {"The supplied path is not valid for the current filesystem or operating system."}}},
        {std::type_index(typeid(IOErrorException)), DiagnosticDefinition{
            DiagnosticCode::IO_ERROR, DiagnosticSeverity::ERROR, "IOErrorException", "file input/output error",
            {"Check that the file or directory is accessible and that the operation can be completed.", "Check the underlying error information for more details."},
            {"The operating system reported an error while performing a file input/output operation."}}},
        {std::type_index(typeid(FileClosedException)), DiagnosticDefinition{
            DiagnosticCode::FILE_CLOSED, DiagnosticSeverity::ERROR, "FileClosedException", "file is closed",
            {"Open the file before attempting to read from or write to it.", "Check that the file has not already been closed."},
            {"File operations cannot be performed on a file handle after it has been closed."}}},
        {std::type_index(typeid(InvalidFileModeException)), DiagnosticDefinition{
            DiagnosticCode::INVALID_FILE_MODE, DiagnosticSeverity::ERROR, "InvalidFileModeException", "invalid file mode",
            {"Check that the file mode is valid and supported by Falx.", "Use a mode appropriate for the intended file operation."},
            {"The supplied file mode is not valid or supported for opening a file."}}},
        {std::type_index(typeid(ExportMutableValueException)), DiagnosticDefinition{
            DiagnosticCode::EXPORT_MUTABLE, DiagnosticSeverity::ERROR, "ExportMutableValueException", "cannot export mutable value",
            {"Export the value as a constant or expose it through a function instead.", "Keep mutable state private to the module and provide functions to access or modify it."},
            {"Mutable values cannot be exported."}}},
        {std::type_index(typeid(TypeCheckError)), DiagnosticDefinition{
            DiagnosticCode::TYPE_CHECK_ERROR, DiagnosticSeverity::ERROR, "TypeCheckError", "type check error",
            {"Check the types of the values involved in this expression."},
            {"Falx checks types before running a program; see TYPING.md for the rules."}}},
        {std::type_index(typeid(TypeMismatchException)), DiagnosticDefinition{
            DiagnosticCode::TYPE_MISMATCH, DiagnosticSeverity::ERROR, "TypeMismatchException", "type mismatch",
            {"Change the value, or change the declared type so that it accepts the value.", "Use '?\?' to give a nullable value a default, or '?' to make the declared type nullable."},
            {"A value can only be used where its type is assignable to the expected type."}}},
        {std::type_index(typeid(NullableValueException)), DiagnosticDefinition{
            DiagnosticCode::NULLABLE_VALUE, DiagnosticSeverity::ERROR, "NullableValueException", "value may be null",
            {"Use '?.' instead of '.' to access a member only when the value is not null.", "Use '?\?' to provide a default, or check the value with '!= null' first."},
            {"A type written 'T?' may hold null, so it cannot be used as a plain 'T' until null has been ruled out."}}},
        {std::type_index(typeid(UnknownTypeException)), DiagnosticDefinition{
            DiagnosticCode::UNKNOWN_TYPE, DiagnosticSeverity::ERROR, "UnknownTypeException", "unknown type",
            {"Check the spelling of the type name.", "Types are the builtin types (int, float, bool, String, any, void, null, Map<K, V>) and structs declared before use."},
            {}}},
        {std::type_index(typeid(InvalidTypeAnnotationException)), DiagnosticDefinition{
            DiagnosticCode::INVALID_TYPE_ANNOTATION, DiagnosticSeverity::ERROR, "InvalidTypeAnnotationException", "invalid type annotation",
            {"Check the shape of the annotation, e.g. 'Map<String, int>', '(int, int) -> int' or 'String?'."},
            {}}},
        {std::type_index(typeid(MissingReturnException)), DiagnosticDefinition{
            DiagnosticCode::MISSING_RETURN, DiagnosticSeverity::ERROR, "MissingReturnException", "missing return",
            {"Return a value on every path through the function, or declare a nullable return type such as 'String?'."},
            {}}},
        {std::type_index(typeid(VoidValueException)), DiagnosticDefinition{
            DiagnosticCode::VOID_VALUE, DiagnosticSeverity::ERROR, "VoidValueException", "void value used",
            {"Only use the result of functions that return a value."},
            {}}},
    };
    return table;
}

} // namespace

const DiagnosticDefinition* DiagnosticRegistry::find(const std::type_info& type) {
    static const std::unordered_map<std::type_index, const DiagnosticDefinition*> index = [] {
        std::unordered_map<std::type_index, const DiagnosticDefinition*> map;
        for (const Entry& entry : entries()) { map.emplace(entry.type, &entry.definition); }
        return map;
    }();
    const auto it = index.find(std::type_index(type));
    return it == index.end() ? nullptr : it->second;
}

const DiagnosticDefinition* DiagnosticRegistry::findByName(const std::string_view name) {
    // Scripts know the base exception as `Exception`; it is registered as FalxThrowable.
    const std::string_view wanted = name == "Exception" ? std::string_view("FalxThrowable") : name;
    for (const Entry& entry : entries()) {
        if (entry.definition.name == wanted) { return &entry.definition; }
    }
    return nullptr;
}

std::vector<const DiagnosticDefinition*> DiagnosticRegistry::allDefinitions() {
    std::vector<const DiagnosticDefinition*> all;
    for (const Entry& entry : entries()) { all.push_back(&entry.definition); }
    return all;
}

} // namespace falx::diagnostics

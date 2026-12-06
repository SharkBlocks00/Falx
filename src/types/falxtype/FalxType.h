//
// Created by SharkBlocks00 on 10/31/2026.
// Copyright (c) Sharx All rights reserved.
//

#pragma once
#include <optional>
#include <algorithm>
#include <any>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include <sstream>

namespace falx::types {



class FalxType {
private:
    std::vector<std::any> m_slots;

public:
    virtual ~FalxType() = default;

    [[nodiscard]] virtual std::string toString() const = 0;
    [[nodiscard]] virtual bool equals(const FalxType& other) const = 0;

    bool operator==(const FalxType& other) const {
        return equals(other);
    }

    bool operator!=(const FalxType& other) const {
        return !equals(other);
    }

};


/// Types are compared by value: the constants below are `const` in a header, so each translation unit has its own copy
/// and comparing the shared_ptrs themselves would never match across files.
[[nodiscard]] inline bool sameType(const std::shared_ptr<const FalxType>& a, const std::shared_ptr<const FalxType>& b) {
    if (a == b) { return true; }
    return a && b && *a == *b;
}

[[nodiscard]] inline bool containsType(const std::vector<std::shared_ptr<const FalxType>>& types, const std::shared_ptr<const FalxType>& wanted) {
    return std::ranges::any_of(types, [&](const auto& candidate) { return sameType(candidate, wanted); });
}

class PrimitiveType final : public FalxType {
private:
    std::string m_name;

public:
    explicit PrimitiveType(std::string name);

    [[nodiscard]] std::string getName() const;
    [[nodiscard]] std::string toString() const override;

    [[nodiscard]] bool equals(const FalxType& other) const override;
};


class UnionType final : public FalxType {
private:
    std::vector<std::shared_ptr<const FalxType>> m_members;

public:
    explicit UnionType(const std::vector<std::shared_ptr<const FalxType>>& members);

    [[nodiscard]] const std::vector<std::shared_ptr<const FalxType>>& getMembers() const;
    [[nodiscard]] std::string toString() const override;

    [[nodiscard]] bool equals(const FalxType& other) const override;
};

class ArrayType final : public FalxType {
private:
    std::shared_ptr<const FalxType> m_elementType;
public:
    explicit ArrayType() = default;
    explicit ArrayType(const std::shared_ptr<const FalxType>& elementType);

    [[nodiscard]] const std::shared_ptr<const FalxType>& getElementType() const;
    [[nodiscard]] std::string toString() const override;

    [[nodiscard]] bool equals(const FalxType& other) const override;
};

class MapType final : public FalxType {
private:
    std::shared_ptr<const FalxType> m_keyType;
    std::shared_ptr<const FalxType> m_valueType;

public:
    explicit MapType() = default;
    explicit MapType(const std::shared_ptr<const FalxType>& keyType, const std::shared_ptr<const FalxType>& valueType);
    [[nodiscard]] const std::shared_ptr<const FalxType>& getKeyType() const;
    [[nodiscard]] const std::shared_ptr<const FalxType>& getValueType() const;

    [[nodiscard]] std::string toString() const override;
    [[nodiscard]] bool equals(const FalxType& other) const override;
};


class TupleType final : public FalxType {
private:
    std::vector<std::shared_ptr<const FalxType>> m_elementTypes;
public:
    explicit TupleType(const std::vector<std::shared_ptr<const FalxType>>& elementTypes);
    [[nodiscard]] const std::vector<std::shared_ptr<const FalxType>>& getElementTypes() const;

    [[nodiscard]] std::string toString() const override;
    [[nodiscard]] bool equals(const FalxType& other) const override;
};



class FunctionType final : public FalxType {
private:
    std::vector<std::shared_ptr<const FalxType>> m_parameterTypes;
    std::shared_ptr<const FalxType> m_returnType;
    std::optional<std::size_t> m_required;
    std::vector<std::string> m_parameterNames;

public:
    explicit FunctionType(
        const std::vector<std::shared_ptr<const FalxType>>& parameterTypes,
        const std::shared_ptr<const FalxType>& returnType,
        std::optional<std::size_t> required = std::nullopt,
        std::vector<std::string> parameterNames = {}
    );

    [[nodiscard]] const std::vector<std::shared_ptr<const FalxType>>&
        getParameterTypes() const;
    [[nodiscard]] const std::shared_ptr<const FalxType>&
        getReturnType() const;
    [[nodiscard]] std::size_t getParameterCount() const;
    [[nodiscard]] const std::vector<std::string>&
        getParameterNames() const;
    [[nodiscard]] const std::optional<std::size_t>&
        getRequired() const;
    [[nodiscard]] std::string toString() const override;
    [[nodiscard]] bool equals(const FalxType& other) const override;
    [[nodiscard]] std::size_t getMinArguments() const;
    [[nodiscard]] std::size_t getMaxArguments() const;
};



class FieldInfo final : public FalxType {
private:
    std::vector<std::any> m_slots{"type", "has_default"};

    std::shared_ptr<const FalxType> m_type;
    bool m_hasDefault;
public:
    explicit FieldInfo(const std::shared_ptr<const FalxType>& type, bool hasDefault);

    [[nodiscard]] const std::shared_ptr<const FalxType>& getType() const;
    [[nodiscard]] bool isDefault() const;

    [[nodiscard]] bool equals(const FalxType& other) const override;
    [[nodiscard]] std::string toString() const override;
};


class StructInfo : public FalxType {
private:
    std::string m_name;
    std::optional<std::string> m_origin{std::nullopt};
    std::map<std::string, FieldInfo> m_fields;
    std::map<std::string, FunctionType> m_methods;
public:
    explicit StructInfo(std::string  name, std::optional<std::string> origin = std::nullopt);

    [[nodiscard]] const std::string& getName() const;
    [[nodiscard]] const std::string& getOrigin() const;
    [[nodiscard]] const std::map<std::string, FieldInfo>& getFields() const;
    [[nodiscard]] const std::map<std::string, FunctionType>& getMethods() const;

    [[nodiscard]] bool equals(const FalxType& other) const override;
    [[nodiscard]] std::string toString() const override;

    void setOrigin(const std::optional<std::string>& origin);
    void setField(const std::string& key, const FieldInfo& info);
    void setMethod(const std::string& key, const FunctionType& method);
};


class StructType final : public FalxType {
private:
    /// Shared on purpose: copies of a StructType (and recursive fields such as `next: Cell?`) must all see the same, still-growing info.
    std::shared_ptr<StructInfo> m_info;
public:
    explicit StructType(StructInfo  info);

    [[nodiscard]] StructInfo &getInfo() const;
    [[nodiscard]] bool equals(const FalxType& other) const override;
    [[nodiscard]] std::string toString() const override;
};


class ModuleType final : public FalxType {
private:
    std::string m_name;
    std::map<std::string, std::shared_ptr<const FalxType>> m_exports;
    std::map<std::string, const StructType> m_types;
public:
    explicit ModuleType(std::string name, const std::map<std::string, std::shared_ptr<const FalxType>>& exports, const std::map<std::string, const StructType>& types={});

    [[nodiscard]] const std::map<std::string, std::shared_ptr<const FalxType>>& getExports() const;
    [[nodiscard]] const std::map<std::string, const StructType>& getTypes() const;
    [[nodiscard]] const std::string& getName() const;

    [[nodiscard]] bool equals(const FalxType& other) const override;
    [[nodiscard]] std::string toString() const override;
};


class TypeVar final : public FalxType {
private:
    std::string m_name;
public:
    explicit TypeVar(std::string name);

    [[nodiscard]] const std::string& getName() const;

    [[nodiscard]] bool equals(const FalxType& other) const override;
    [[nodiscard]] std::string toString() const override;
};

// Literals

const std::shared_ptr<const FalxType> NULL_LITERAL = std::make_shared<PrimitiveType>("null");
const std::shared_ptr<const FalxType> INTEGER_LITERAL = std::make_shared<PrimitiveType>("int");
const std::shared_ptr<const FalxType> FLOAT_LITERAL = std::make_shared<PrimitiveType>("float");
const std::shared_ptr<const FalxType> BOOLEAN_LITERAL = std::make_shared<PrimitiveType>("bool");
const std::shared_ptr<const FalxType> STRING_LITERAL = std::make_shared<PrimitiveType>("String");
const std::shared_ptr<const FalxType> ANY = std::make_shared<PrimitiveType>("any");
const std::shared_ptr<const FalxType> VOID = std::make_shared<PrimitiveType>("void");
const std::shared_ptr<const FalxType> NEVER = std::make_shared<PrimitiveType>("never");
const std::shared_ptr<const FalxType> EXCEPTION = std::make_shared<PrimitiveType>("Exception");
const std::shared_ptr<const FalxType> FILE_OBJECT = std::make_shared<PrimitiveType>("File");

// Methods

std::shared_ptr<const FalxType> makeUnion(const std::vector<std::shared_ptr<const FalxType>>& members);
std::shared_ptr<const FalxType> makeNullable(const std::shared_ptr<const FalxType>& type);
std::vector<std::shared_ptr<const FalxType>> membersOf(const std::shared_ptr<const FalxType>& type);
bool isNullable(const std::shared_ptr<const FalxType>& type);
std::shared_ptr<const FalxType> nonNull(const std::shared_ptr<const FalxType>& type);
std::shared_ptr<const FalxType> substitute(const std::shared_ptr<const FalxType>& type, const std::map<std::string, std::shared_ptr<const FalxType>>& bindings);

} // namespace falx::types

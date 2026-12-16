#include <gtest/gtest.h>

#include <memory>

#include "runtime/core/object/object.h"

class ObjectHandleTestObject final : public dodoe::Object {
public:
    explicit ObjectHandleTestObject(const dodoe::ObjectID& id)
        : Object(id) {}

    [[nodiscard]] const char* getObjectTypeName() const override { return "ObjectHandleTestObject"; }
};

TEST(ObjectHandle, InvalidatesAllCopiesAfterDestroy) {
    const dodoe::ObjectID id{dodoe::UUID(100), 0};
    auto object = std::make_unique<ObjectHandleTestObject>(id);
    const dodoe::InstanceID instance_id = object->getInstanceID();
    const dodoe::UInt32 generation = object->getGeneration();
    const dodoe::ObjectHandle handle = object->getHandle();
    dodoe::ObjectHandle copy = handle;

    ASSERT_TRUE(handle.isValid());
    EXPECT_EQ(handle.get(), object.get());
    EXPECT_EQ(copy.get(), object.get());

    object.reset();

    EXPECT_EQ(handle.get(), nullptr);
    EXPECT_EQ(copy.get(), nullptr);
    EXPECT_FALSE(handle.isValid());
    EXPECT_FALSE(copy.isValid());
    EXPECT_FALSE(dodoe::Object::isAlive(instance_id, generation));

    const dodoe::ObjectHandle identity_only(instance_id, generation);
    EXPECT_EQ(identity_only.get(), nullptr);
}

TEST(ObjectHandle, IdentityFallbackRequiresGeneration) {
    const dodoe::ObjectID id{dodoe::UUID(101), 0};
    auto object = std::make_unique<ObjectHandleTestObject>(id);
    const dodoe::InstanceID instance_id = object->getInstanceID();
    const dodoe::UInt32 generation = object->getGeneration();

    const dodoe::ObjectHandle matching(instance_id, generation);
    const dodoe::ObjectHandle stale(instance_id, generation + 1);
    EXPECT_EQ(matching.get(), object.get());
    EXPECT_EQ(stale.get(), nullptr);

    object.reset();
    EXPECT_EQ(matching.get(), nullptr);
}

TEST(ObjectRegistry, UsesFullObjectIdKey) {
    const dodoe::ObjectID first{dodoe::UUID(1), 0};
    const dodoe::ObjectID second{dodoe::UUID(0x100000001ULL), 1};
    auto first_object = std::make_unique<ObjectHandleTestObject>(first);
    auto second_object = std::make_unique<ObjectHandleTestObject>(second);

    EXPECT_NE(first_object->getInstanceID(), 0u);
    EXPECT_NE(second_object->getInstanceID(), 0u);
    EXPECT_NE(first_object->getInstanceID(), second_object->getInstanceID());
    EXPECT_EQ(dodoe::Object::FindInstanceID(first), first_object->getInstanceID());
    EXPECT_EQ(dodoe::Object::FindInstanceID(second), second_object->getInstanceID());
    EXPECT_EQ(dodoe::Object::FindObjectFromInstanceID(dodoe::Object::FindInstanceID(first)), first_object.get());
    EXPECT_EQ(dodoe::Object::FindObjectFromInstanceID(dodoe::Object::FindInstanceID(second)), second_object.get());
}

TEST(ObjectRegistry, RejectsDuplicateObjectId) {
    const dodoe::ObjectID id{dodoe::UUID(102), 0};
    auto first = std::make_unique<ObjectHandleTestObject>(id);
    const dodoe::InstanceID first_instance_id = first->getInstanceID();
    auto duplicate = std::make_unique<ObjectHandleTestObject>(id);

    EXPECT_NE(first_instance_id, 0u);
    EXPECT_EQ(duplicate->getInstanceID(), 0u);
    EXPECT_FALSE(duplicate->getHandle().isAssigned());
    EXPECT_FALSE(duplicate->getHandle().isValid());
    EXPECT_EQ(dodoe::Object::FindInstanceID(id), first->getInstanceID());
    EXPECT_EQ(dodoe::Object::FindObjectFromInstanceID(first->getInstanceID()), first.get());

    duplicate.reset();
    EXPECT_EQ(dodoe::Object::FindInstanceID(id), first->getInstanceID());
    EXPECT_EQ(dodoe::Object::FindObjectFromInstanceID(first->getInstanceID()), first.get());

    first.reset();
    EXPECT_EQ(dodoe::Object::FindInstanceID(id), 0u);
    EXPECT_EQ(dodoe::Object::FindObjectFromInstanceID(first_instance_id), nullptr);
}

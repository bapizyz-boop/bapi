#include <gtest/gtest.h>
#include "example_chat.h"  // Include your actual chat component header here

// Test fixture for ExampleChat
class ExampleChatTest : public ::testing::Test {
protected:
    ExampleChat chat;

    void SetUp() override {
        
        chat.initialize();
    }

    void TearDown() override {
        
        chat.cleanup();
    }
};

// Test case for sending a message
TEST_F(ExampleChatTest, SendMessage) {
    std::string message = "Hello, world!";
    ASSERT_TRUE(chat.sendMessage(message));
}

// Test case for receiving a message
TEST_F(ExampleChatTest, ReceiveMessage) {
    // Assuming there's a way to simulate receiving a message
    chat.simulateReceiveMessage("Hello from the other side!");
    ASSERT_EQ("Hello from the other side!", chat.getLastReceivedMessage());
}



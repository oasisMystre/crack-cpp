#include <gtest/gtest.h>
#include <memory>

#include "async/utility.hxx"

TEST(CancellationTokenParentOnly, CancelSuccessfully) {
  std::shared_ptr<CancellationToken> cancellation_token =
      CancellationToken::create();

  EXPECT_FALSE(cancellation_token->is_cancelled());

  cancellation_token->cancel();

  EXPECT_TRUE(cancellation_token->is_cancelled());
}

TEST(CancellationTokenShouldCancelChildOnly, CancelChildSuccessfully) {
  std::shared_ptr<CancellationToken> cancellation_token =
      CancellationToken::create();

  std::shared_ptr<CancellationToken> child_token = cancellation_token->child();

  EXPECT_FALSE(cancellation_token->is_cancelled());

  child_token->cancel();

  EXPECT_FALSE(cancellation_token->is_cancelled());
  EXPECT_TRUE(child_token->is_cancelled());
}

TEST(CancellationTokenParentShouldCancelChildren, CancelParentAndChildrenSuccessfully) {
  std::shared_ptr<CancellationToken> cancellation_token =
      CancellationToken::create();

  std::shared_ptr<CancellationToken> child_token = cancellation_token->child();

  EXPECT_FALSE(cancellation_token->is_cancelled());

  cancellation_token->cancel();

  EXPECT_TRUE(cancellation_token->is_cancelled());
  EXPECT_TRUE(child_token->is_cancelled());
}

#include <algorithm>
#include <atomic>
#include <memory>
#include <mutex>
#include <optional>
#include <vector>

class CancellationToken
    : public std::enable_shared_from_this<CancellationToken> {
private:
  std::atomic<bool> cancelled{false};

  std::mutex lock;

  std::optional<std::weak_ptr<CancellationToken>> parent;
  std::vector<std::shared_ptr<CancellationToken>> children;

  explicit CancellationToken(
      std::optional<std::weak_ptr<CancellationToken>> parent)
      : parent(std::move(parent)) {}

  void remove_child(const CancellationToken *child) {
    std::lock_guard<std::mutex> guard(lock);

    children.erase(std::remove_if(
        children.begin(), children.end(),
        [child](const std::shared_ptr<CancellationToken> &token) {
          return token.get() == child;
        }));
  }

public:
  static std::shared_ptr<CancellationToken> create() {
    return std::shared_ptr<CancellationToken>();
  }

  void cancel() {
    if (cancelled.exchange(true))
      return;

    std::vector<std::shared_ptr<CancellationToken>> pending;

    {
      std::lock_guard<std::mutex> guard(lock);
      pending.swap(children);
    }

    for (std::shared_ptr<CancellationToken> &child : pending)
      child->cancel();
  }

  bool is_cancelled() const {
    if (cancelled.load())
      return true;

    if (parent.has_value()) {
      if (std::shared_ptr<CancellationToken> owner = parent->lock())
        return owner->is_cancelled();
    }

    return false;
  }

  std::shared_ptr<CancellationToken> child() {
    std::shared_ptr<CancellationToken> token(weak_from_this());

    {
      std::lock_guard<std::mutex> guard(lock);

      if (cancelled.load()) {
        token->cancel();
        
        return token;
      }

      children.push_back(token);
    }

    return token;
  }
};

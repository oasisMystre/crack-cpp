#include <algorithm>
#include <atomic>
#include <memory>
#include <mutex>
#include <vector>

#include "async/utility.hxx"

CancellationToken::CancellationToken(std::weak_ptr<CancellationToken> parent)
    : parent(std::move(parent)) {}

void CancellationToken::remove_child(const CancellationToken *child) {
  std::lock_guard<std::mutex> guard(lock);

  children.erase(
      std::remove_if(children.begin(), children.end(),
                     [child](const std::shared_ptr<CancellationToken> &token) {
                       return token.get() == child;
                     }),
      children.end());
}

std::shared_ptr<CancellationToken> CancellationToken::create() {
  return std::shared_ptr<CancellationToken>(new CancellationToken({}));
}

void CancellationToken::cancel() {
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

bool CancellationToken::is_cancelled() const {
  if (cancelled.load())
    return true;

  if (std::shared_ptr<CancellationToken> owner = parent.lock())
    return owner->is_cancelled();

  return false;
}

std::shared_ptr<CancellationToken> CancellationToken::child() {
  std::shared_ptr<CancellationToken> token = std::shared_ptr<CancellationToken>(
      new CancellationToken(weak_from_this()));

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

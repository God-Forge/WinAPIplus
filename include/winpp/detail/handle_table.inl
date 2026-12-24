// 唯一实现源：统一句柄表（槽位复用池 + generation 唯一 ID + 引用计数）
#include <winpp/core/handle.hpp>

#include <map>
#include <mutex>
#include <utility>
#include <vector>

namespace winpp {
namespace detail {

class HandleTable {
public:
    struct Slot {
        std::shared_ptr<InternalHandleBase> obj;
        HandleKind   kind;
        unsigned int generation;
        unsigned int refCount;
        bool         alive;

        Slot() : obj(), kind(HandleKind::invalid), generation(0), refCount(0), alive(false) {}
    };

    unsigned long long insert(const std::shared_ptr<InternalHandleBase>& obj, HandleKind kind) {
        std::lock_guard<std::mutex> lock(m_mutex);

        unsigned int idx = 0;
        std::vector<unsigned int>& pool = m_freePool[kind];
        if (!pool.empty()) {
            idx = pool.back();
            pool.pop_back();
        } else {
            idx = static_cast<unsigned int>(m_slots.size());
            m_slots.push_back(Slot());
        }

        Slot& s = m_slots[idx];
        ++s.generation;
        if (s.generation == 0) s.generation = 1;
        s.obj = obj;
        s.kind = kind;
        s.refCount = 1;   // 返回给调用方的那一个 handle
        s.alive = true;
        return makeID(idx, s.generation);
    }

    void retain(unsigned long long id) noexcept {
        std::lock_guard<std::mutex> lock(m_mutex);
        Slot* s = find(id);
        if (s != nullptr && s->alive && s->refCount != 0xffffffffu) {
            ++s->refCount;
        }
    }

    void release(unsigned long long id) noexcept {
        std::shared_ptr<InternalHandleBase> dying;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            Slot* s = find(id);
            if (s == nullptr || !s->alive || s->refCount == 0) return;

            --s->refCount;
            if (s->refCount == 0) {
                dying = std::move(s->obj);
                const HandleKind k = s->kind;
                s->kind = HandleKind::invalid;
                s->alive = false;
                m_freePool[k].push_back(indexOf(id));
            }
        }
        // dying 在锁外析构，允许资源释放逻辑间接访问句柄表。
    }

    std::shared_ptr<InternalHandleBase> lock(unsigned long long id, HandleKind kind) noexcept {
        std::shared_ptr<InternalHandleBase> obj;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            Slot* s = find(id);
            if (s == nullptr || !s->alive || s->kind != kind) {
                return obj;
            }
            obj = s->obj;
        }
        // 在表锁之外做存活探测（IsWindow 等系统调用），避免锁内回调。
        if (!obj || !obj->IsAlive()) return std::shared_ptr<InternalHandleBase>();
        return obj;
    }

    bool valid(unsigned long long id, HandleKind kind) noexcept {
        std::shared_ptr<InternalHandleBase> obj;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            Slot* s = find(id);
            if (s == nullptr || !s->alive || s->kind != kind || !s->obj) return false;
            obj = s->obj;
        }
        return obj->IsAlive();
    }

private:
    static unsigned long long makeID(unsigned int idx, unsigned int generation) noexcept {
        return (static_cast<unsigned long long>(generation) << 32) |
               static_cast<unsigned long long>(idx + 1u);
    }

    static unsigned int indexOf(unsigned long long id) noexcept {
        return static_cast<unsigned int>(id & 0xffffffffull) - 1u;
    }

    static unsigned int generationOf(unsigned long long id) noexcept {
        return static_cast<unsigned int>(id >> 32);
    }

    Slot* find(unsigned long long id) noexcept {
        if (id == 0) return nullptr;
        const unsigned int low = static_cast<unsigned int>(id & 0xffffffffull);
        if (low == 0) return nullptr;
        const unsigned int idx = low - 1u;
        if (idx >= m_slots.size()) return nullptr;
        Slot& s = m_slots[idx];
        if (s.generation != generationOf(id)) return nullptr;
        return &s;
    }

    std::mutex m_mutex;
    std::vector<Slot> m_slots;
    std::map<HandleKind, std::vector<unsigned int> > m_freePool;
};

inline HandleTable& handleTable() {
    static HandleTable* inst = new HandleTable();
    return *inst;
}

WINPP_INLINE void retainHandle(unsigned long long id) noexcept {
    if (id != 0) handleTable().retain(id);
}

WINPP_INLINE void releaseHandle(unsigned long long id) noexcept {
    if (id != 0) handleTable().release(id);
}

WINPP_INLINE unsigned long long insertHandle(const std::shared_ptr<InternalHandleBase>& obj,
                                             HandleKind kind) {
    return handleTable().insert(obj, kind);
}

WINPP_INLINE std::shared_ptr<InternalHandleBase> lockHandle(unsigned long long id,
                                                            HandleKind kind) noexcept {
    return handleTable().lock(id, kind);
}

WINPP_INLINE bool isValidHandle(unsigned long long id, HandleKind kind) noexcept {
    return handleTable().valid(id, kind);
}

}  // namespace detail
}  // namespace winpp

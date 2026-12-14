//
// Created by Administrator on 2026/2/19.
//

#ifndef SUPERMARIOPROJECT_CLASSFACTORY_H
#define SUPERMARIOPROJECT_CLASSFACTORY_H
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <type_traits>
#include "Logger.h"

namespace Feather2D {
    // ============ 通用工厂模板（按参数签名区分） ============
    template<typename BaseClass, typename... Args>
    class ClassFactory {
    public:
        using CreatorFunc = std::function<std::shared_ptr<BaseClass>(Args...)>;

        static ClassFactory& Instance() {
            static ClassFactory instance;
            return instance;
        }

        // 注册类
        void Register(const std::string& name, CreatorFunc creator) {
            creators_[name] = std::move(creator);
#ifdef FEATHER2D_DEBUG
            FEATHER2D_LOG_DEBUG("注册类型：%s (参数：%zu)", name.c_str(), sizeof...(Args));
#endif
        }

        // 创建对象
        std::shared_ptr<BaseClass> Create(const std::string& name, Args... args) {
            auto it = creators_.find(name);
            if (it != creators_.end()) {
                return it->second(std::forward<Args>(args)...);
            }
#ifdef FEATHER2D_DEBUG
            FEATHER2D_LOG_ERROR("未注册类型：%s", name.c_str());
#endif
            return nullptr;
        }

        // 检查是否注册
        bool IsRegistered(const std::string& name) const {
            return creators_.find(name) != creators_.end();
        }

    private:
        ClassFactory() = default;
        std::unordered_map<std::string, CreatorFunc> creators_;
    };


}

#endif //SUPERMARIOPROJECT_CLASSFACTORY_H
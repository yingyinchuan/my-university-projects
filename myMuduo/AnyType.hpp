#pragma once

#include "Common.hpp"

class Any
{
public:
	Any() : content_(nullptr)
	{
	}

	template <class T>
	Any(const T &value)
		: content_(new placeholder<T>(value))
	{
	}

	Any(const Any &other)
	{
		content_ = other.content_ ? other.content_->clone() : nullptr;
	}

	~Any()
	{
		delete content_;
	}

	template <class T>
	T *get()
	{
		assert(content_ != nullptr);
		auto derived = dynamic_cast<placeholder<T> *>(content_);
		assert(derived != nullptr);

		return &derived->val_;
	}

	Any &AnySwap(Any &other)
	{
		if (this != &other)
			swap(other.content_, content_);

		return *this;
	}

	template <class T>
	Any &operator=(const T &value)
	{
		Any temp(value);
		return AnySwap(temp);
	}

	Any &operator=(const Any &other)
	{
		Any temp(other);
		return AnySwap(temp);
	}

	Any &operator=(Any &&other) noexcept
	{
		if (this != &other)
		{
			delete content_;
			content_ = other.content_;
			other.content_ = nullptr;
		}
		return *this;
	}

private:
	class holder
	{
	public:
		virtual ~holder() {}
		virtual const type_info &type() = 0;
		virtual holder *clone() = 0;
	};

	holder *content_;

	template <class T>
	class placeholder : public holder
	{
	public:
		placeholder(const T &val) : val_(val)
		{
		}

		const type_info &type() override
		{
			return typeid(T);
		}

		holder *clone() override
		{
			return new placeholder(val_);
		}

	public:
		T val_;
	};
};
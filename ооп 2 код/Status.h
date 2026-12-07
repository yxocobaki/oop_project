#pragma once

#include <memory>
#include <string>

class Status {
public:
	virtual ~Status() = default;

	virtual bool try_merge(const Status& other) = 0;
	virtual bool is_expired() const = 0;
	virtual std::string description() const = 0;
	virtual std::unique_ptr<Status> clone() const = 0;
};
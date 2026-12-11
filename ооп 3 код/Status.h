#pragma once

#include "StatusType.h"

#include <memory>
#include <string>

class Status {
public:
	virtual ~Status() = default;

	virtual StatusType type() const = 0;
	virtual int state_value() const = 0;
	virtual bool try_merge(const Status& other) = 0;
	virtual bool is_expired() const = 0;
	virtual std::string description() const = 0;
	virtual std::unique_ptr<Status> clone() const = 0;
};
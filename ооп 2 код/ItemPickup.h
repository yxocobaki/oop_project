#pragma once

#include "Item.h"
#include "Status.h"

class Robot;

class ItemPickup : public Status {
public:
	explicit ItemPickup(std::unique_ptr<Item> item);
	ItemPickup(const ItemPickup& other);

	void on_apply(Robot& robot);
	bool try_merge(const Status&) override { return false; }
	bool is_expired() const override { return item_ == nullptr; }
	std::unique_ptr<Status> clone() const override { return std::make_unique<ItemPickup>(*this); }
	std::string description() const override;

private:
	std::unique_ptr<Item> item_;
};
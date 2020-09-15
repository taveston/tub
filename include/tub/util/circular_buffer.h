#pragma once
#include <vector>

namespace tub
{
	// Basically a deque, but with a internal buffer that wraps around, ensuring that storage is
	// only reallocated when the number of elements increases. This reduces heap churn when one end
	// of the collection regularly grows but the size does not change by much. Note that unlike a
	// deque, iterators may be invalidated by insertion.
	template <class T>
	class circular_buffer
	{
	private:
		using storage_type = std::aligned_union_t<1, T>;

	public:
		class iterator {
		public:
                using value_type = T;
                using reference = T&;
                using pointer = T*;
                using iterator_category = std::forward_iterator_tag;
                using difference_type = std::ptrdiff_t;

                iterator operator++()
				{
					auto i = *this;
					offset = container.offset(offset, 1);
					return i;
				}

                iterator operator++(int)
				{
					offset = container.offset(offset, 1);
					return *this;
				}

                reference operator*()
				{
					return *reinterpret_cast<T*>(&container.buffer[offset]);
				}

                pointer operator->()
				{
					return reinterpret_cast<T*>(&container.buffer[offset]);
				}

                bool operator==(const iterator& rhs) const
				{
					return container == rhs.container && offset == rhs.offset;
				}

                bool operator!=(const iterator& rhs) const
				{
					return !(*this == rhs);
				}

				iterator(circular_buffer& container, std::size_t offset)
					: container(&container), offset(offset)
				{
				}
		private:
			circular_buffer* container;
			std::size_t offset;
		};

		class const_iterator {
		public:
                using value_type = T;
                using reference = const T&;
                using pointer = const T*;
                using iterator_category = std::forward_iterator_tag;
                using difference_type = std::ptrdiff_t;

                const_iterator operator++()
				{
					auto i = *this;
					offset = container.offset(offset, 1);
					return i;
				}

                const_iterator operator++(int)
				{
					offset = container.offset(offset, 1);
					return *this;
				}

                reference operator*()
				{
					return *reinterpret_cast<T*>(&container.buffer[offset]);
				}

                pointer operator->()
				{
					return reinterpret_cast<T*>(&container.buffer[offset]);
				}

                bool operator==(const iterator& rhs) const
				{
					return container == rhs.container && offset == rhs.offset;
				}

                bool operator!=(const iterator& rhs) const
				{
					return !(*this == rhs);
				}

				const_iterator(const circular_buffer& container, std::size_t offset)
					: container(&container), offset(offset)
				{
				}
		private:
			const circular_buffer* container;
			std::size_t offset;
		};

		explicit circular_buffer(std::size_t capacity = 0)
		{
			ensure_capacity(capacity ? capacity : 16);
		}

		~circular_buffer()
		{
			clear();
		}

		circular_buffer(circular_buffer&&) = default;

		circular_buffer& operator=(circular_buffer&&) = default;

		circular_buffer(const circular_buffer& other)
		{
			clear();
			ensure_capacity(other.size());
			for (const auto& entry : other) {
				push_back(entry);
			}
		}

		circular_buffer operator=(const circular_buffer& other)
		{
			ensure_capacity(other.size());
			for (const auto& entry : other) {
				push_back(entry);
			}
		}

		std::size_t size() const
		{
			return entry_count;
		}

		std::size_t capacity() const
		{
			return buffer_size ? buffer_size - 1 : 0;
		}

		iterator begin()
		{
			return iterator(*this, head);
		}

		iterator end()
		{
			return iterator(*this, offset(tail, 1));
		}

		const_iterator begin()
		{
			return iterator(*this, head);
		}

		const_iterator end()
		{
			return iterator(*this, offset(tail, 1));
		}

		T& front()
		{
			return reinterpret_cast<T*>(buffer)[head];
		}

		const T& front() const
		{
			return reinterpret_cast<const T*>(buffer)[head];
		}

		T& back()
		{
			return reinterpret_cast<T*>(buffer)[tail];
		}

		const T& back() const
		{
			return reinterpret_cast<const T*>(buffer)[tail];
		}

		bool empty() const
		{
			return size() == 0;
		}

		void clear()
		{
			std::destroy(begin(), end());
			head = 0;
			tail = 0;
			entry_count = 0;
		}

		void pop_front()
		{
			if (!empty()) {
				head = offset(head, -1);
				--entry_count;
			}
		}

		void pop_back()
		{
			if (!empty()) {
				tail = offset(tail, -1);
				--entry_count;
			}
		}

		void push_front(T value)
		{
			ensure_capacity(count() + 1);

			head = offset(head, -1);
			++entry_count;

			std::construct_at(buffer + head, std::move(value))
		}

		void push_back(T value)
		{
			ensure_capacity(count() + 1);

			tail = offset(tail, 1);
			++entry_count;

			std::construct_at(buffer + tail, std::move(value))
		}

	private:
		std::size_t offset(std::size_t from, std::ptrdiff_t by) const
		{
			std::ptrdiff_t pos = from + by;
			if (pos < 0) {
				return pos + buffer_size;
			} else if (pos >= buffer_size) {
				return pos - buffer_size;
			} else {
				return pos;
			}
		}

		void ensure_capacity(std::size_t required)
		{
			if (capacity() < required)
			{
				required = size() + std::max(required, size());

				auto new_buffer_size = required + 1;
				auto new_buffer = std::make_unique<storage_type[]>(new_buffer_size);

				std::uninitalized_move(begin(), end(), reinterpret_cast<T*>(new_buffer.get()));
				std::destroy(begin(), end());

				buffer = std::move(new_buffer);
				buffer_size = new_buffer_size;
				head = 0;
				tail = size() - 1;
			}
		}

		std::unique_ptr<storage_type[]> buffer = nullptr;
		std::size_t buffer_size = 0;
		std::size_t entry_count = 0;
		std::size_t head = 0;
		std::size_t tail = 0;
	};
}

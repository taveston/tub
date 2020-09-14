#pragma once
#include <vector>

namespace tub
{
	// Basically just a deque, but with a internal buffer that wraps around, ensuring that storage
	// is only reallocated when the number of elements increases. Unlike a deque, iterators may be
	// invalidated by insertion.
	template <class T>
	class circular_buffer
	{
	private:
		using storage_type = std::aligned_union_t<1, T>;
		using buffer_type = std::vector<storage_type>;

	public:
		class iterator {
		public:
			iterator(circular_buffer& container, std::size_t offset);
		};

		explicit circular_buffer(std::size_t capacity = 0)
			: values(size == 0 ? 16 : size)
		{
		}

		~circular_buffer()
		{
			std::destroy(begin(), end());
		}


		std::size_t size() const
		{
			return entry_count;
		}

		std::size_t capacity() const
		{
			return values.size();
		}

		T& front()
		{
			return buffer[head];
		}

		const T& front() const
		{
			return buffer[head];
		}

		T& back()
		{
			return buffer[tail];
		}

		const T& back() const
		{
			return buffer[tail];
		}

		bool empty() const
		{
			return size() == 0;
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
				return pos + capacity();
			} else if (pos >= capacity()) {
				return pos - capacity();
			} else {
				return pos;
			}
		}

		void ensure_capacity(std::size_t required)
		{
			if (capacity() < required)
			{
				required = size() + std::max(required, size());
				buffer_type new_buffer(required);
				std::uninitalized_move(begin(), end(), new_buffer.begin());
				std::destroy(begin(), end());
				buffer = std::move(buffer_type);
				head = 0;
				tail = size() - 1;
			}
		}

		buffer_type buffer;
		std::size_t entry_count = 0;
		std::size_t head = 0;
		std::size_t tail = 0;
	};
}

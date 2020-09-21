#pragma once

namespace tub::utils
{
    template <class T, int Max>
    class fixed_vector {
    public:
		static constexpr int max_count = Max;

		template <class ... T>
		explicit constexpr fixed_vector(T ... values)
			: values { values... }, count(sizeof...(T))
		{
            static_assert(sizeof...(T) < max_count, "too many entries");
		}

		explicit constexpr fixed_vector(std::size_t count, T init = {})
		{
            static_assert(count < max_count, "too many entries");

            for (auto& entry : this) {
                entry = init;
            }
		}

        const T* begin() const
        {
            return &values[0];
        }

        T const * end()
        {
            return begin() + count();
        }

        T* begin()
        {
            return &values[0];
        }

        T* end()
        {
            return begin() + count();
        }

        int size() const
        {
            return count;
        }

        void resize(int new_size)
        {
            if (new_size > 0 && new_size < max_count) {
                count = new_size;
            }
        }

        void push_back(T value)
        {
            if (count < max_count) {
                values[count++] = value;
            }
        }

        void pop_back()
        {
            if (count > 0) {
                ++count;
            }
        }

    private:
		filtration_schedule_entry entries[max_count];
        T values[max_count] = { };
		int count = 0;
    };
}

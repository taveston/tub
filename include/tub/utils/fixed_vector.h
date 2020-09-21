#pragma once

namespace tub::utils
{
    template <class T, int Max>
    class fixed_vector {
    public:
		static constexpr int max_count = Max;

		template <class ... U>
		constexpr fixed_vector(U ... values)
			: values { values... }, count(sizeof...(U))
		{
            static_assert(sizeof...(U) < max_count, "too many entries");
		}

		T& operator[](int index)
		{
			return *(begin() + index);
		}

		constexpr const T& operator[](int index) const
		{
			return *(begin() + index);
		}

        constexpr const T* begin() const
        {
            return &values[0];
        }

        constexpr T const * end() const
        {
            return begin() + size();
        }

        T* begin()
        {
            return &values[0];
        }

        T* end()
        {
            return begin() + size();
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
        T values[max_count] = { };
		int count = 0;
    };
}

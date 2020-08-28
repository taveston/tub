#include "tub/hardware/unipi.h"
#include <iostream>
#include <thread>
#include <chrono>
#include <iomanip>

using namespace tub;
using namespace std;

int main()
{
	auto unipi = tub::unipi();
	unipi.configure_digital_input(unipi_all_inputs, true);
	unipi.configure_analog_input(0, true);

	cout << "Monitoring unipi inputs" << endl;
	cout << "|AI0    |AI1    |I01|I02|I03|I04|I05|I05|I06|I07|I08|I09|I10|I11|I12|I13|I13|" << endl;
	cout << "";

	while (true) {
		float ai1 = unipi.analog_input(0);
		float ai2 = unipi.analog_input(1);
		bool i01 = unipi.digital_input(0);
		bool i02 = unipi.digital_input(1);
		bool i03 = unipi.digital_input(2);
		bool i04 = unipi.digital_input(3);
		bool i05 = unipi.digital_input(4);
		bool i06 = unipi.digital_input(5);
		bool i07 = unipi.digital_input(6);
		bool i08 = unipi.digital_input(7);
		bool i09 = unipi.digital_input(8);
		bool i10 = unipi.digital_input(9);
		bool i11 = unipi.digital_input(10);
		bool i12 = unipi.digital_input(11);
		bool i13 = unipi.digital_input(12);
		bool i14 = unipi.digital_input(13);

		cout << '\r';
		cout << fixed << setw(8) << setprecision(7) << ai1 << ai2 << setw(4)
			<< i01 << i02 << i03 << i04 << i05 << i06 << i07
			<< i08 << i09 << i10 << i11 << i12 << i13 << i14;

		this_thread::sleep_for(100ms);
	}

	return 0;
}

#include <iostream>
#include <string>
#include <fstream>
#include <iomanip>
#include <cmath>
#include <conio.h>
#include <windows.h>

using namespace std;

struct Task {
	string name;
	double deadline;
	double duration;
	int quadrant;
	bool completed;
	double hours_run;
	int state;
};

void enable_ansi_colors() {
	HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
	DWORD dwMode = 0;
	GetConsoleMode(hOut, &dwMode);
	dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
	SetConsoleMode(hOut, dwMode);
}

void loginUser(string& username) {
	string password;
	cout << "Username: ";
	getline(cin, username);
	cout << "Password: ";
	getline(cin, password);

	ifstream usersIn("users.txt");
	string savedUser, savedPass;
	bool found = false;

	if (usersIn.is_open()) {
		while (getline(usersIn, savedUser) && getline(usersIn, savedPass)) {
			if (savedUser == username) {
				found = true;
				if (savedPass != password) {
					cout << "Wrong password! Guest session active.\n";
					username += "_session";
				}
				break;
			}
		}
		usersIn.close();
	}

	if (!found) {
		ofstream usersOut("users.txt", ios::app);
		if (usersOut.is_open()) {
			usersOut << username << endl;
			usersOut << password << endl;
			usersOut.close();
		}
	}
}

void savefile(Task task[], int taskcount, const string& username) {
	if (taskcount <= 0) return;

	ofstream fileout((username + "_weekly_history.txt").c_str(), ios::app);
	if (!fileout.is_open()) return;

	for (int i = 0; i < taskcount; i++) {
		if (task[i].state == -1) continue;
		fileout << task[i].name << "\n" << task[i].duration << "\n"
			<< task[i].deadline << "\n" << task[i].quadrant << "\n"
			<< task[i].completed << endl;
	}
	fileout.close();
}

void viewhistory(const string& username) {
	ifstream filein((username + "_weekly_history.txt").c_str());
	if (!filein.is_open()) {
		cout << "No history found.\n";
		return;
	}

	cout << "\nHISTORY (" << username << ")\n";
	string t_name;
	double t_dur, t_dead;
	int t_quad;
	bool t_comp;
	int idx = 1;

	while (getline(filein, t_name)) {
		if (!(filein >> t_dur >> t_dead >> t_quad >> t_comp)) break;
		filein.ignore(1000, '\n');

		cout << idx++ << ". " << setw(16) << left << t_name
			<< " | " << t_dur << "h / DL:" << t_dead << "h | Q" << t_quad << " | "
			<< (t_comp ? "DONE" : "MISSED") << endl;
	}

	if (idx == 1) cout << "History is empty.\n";
	filein.close();
}

void addtask(Task task[], int& taskcount, bool single_inject = false) {
	char choice = 'n';
	do {
		if (taskcount >= 50) {
			cout << "Max 50 tasks reached.\n";
			return;
		}
		if (!single_inject) cin.ignore(1000, '\n');
		cout << "Task Name: ";
		getline(cin, task[taskcount].name);

		do {
			cout << "Deadline (1-168h): ";
			cin >> task[taskcount].deadline;
		} while (task[taskcount].deadline <= 0 || task[taskcount].deadline > 168);

		do {
			cout << "Duration (hours): ";
			cin >> task[taskcount].duration;
		} while (task[taskcount].duration <= 0);

		int imp, urg;
		cout << "Important (1/0) & Urgent (1/0): ";
		cin >> imp >> urg;

		if (imp == 1 && urg == 1) task[taskcount].quadrant = 1;
		else if (imp == 1 && urg == 0) task[taskcount].quadrant = 2;
		else if (imp == 0 && urg == 1) task[taskcount].quadrant = 3;
		else task[taskcount].quadrant = 4;

		task[taskcount].completed = false;
		task[taskcount].hours_run = 0;
		task[taskcount].state = 1;
		taskcount++;

		if (single_inject) break;

		cout << "Add another? (c = yes, any key = run): ";
		cin >> choice;
	} while (choice == 'c' || choice == 'C');
}

void filter_impossible_tasks(Task task[], int taskcount) {
	for (int i = 0; i < taskcount; i++) {
		if (task[i].state == 1 && task[i].duration > task[i].deadline) {
			cout << "\n[!] IMPOSSIBLE: " << task[i].name
				<< " (" << task[i].duration << "h > " << task[i].deadline << "h)\n";
			cout << "1. Cut to " << task[i].deadline << "h   2. Discard: ";
			int c;
			cin >> c;
			while (c != 1 && c != 2) {
				cin >> c;
			}
			if (c == 1) task[i].duration = task[i].deadline;
			else task[i].state = -1;
		}
	}
}

void sort_tasks(Task task[], int taskcount, int algo_choice) {
	if (algo_choice == 1) return;

	for (int i = 0; i < taskcount - 1; i++) {
		for (int j = 0; j < taskcount - i - 1; j++) {
			double rem1 = (task[j].state == 1 || task[j].state == 2) ? (task[j].duration - task[j].hours_run) : 999999;
			double rem2 = (task[j + 1].state == 1 || task[j + 1].state == 2) ? (task[j + 1].duration - task[j + 1].hours_run) : 999999;
			if (rem1 > rem2) {
				Task temp = task[j];
				task[j] = task[j + 1];
				task[j + 1] = temp;
			}
		}
	}
}

void print_loading_bar(double hours_run, double duration, int quadrant) {
	int blocks = 14;
	int filled = (duration > 0) ? (int)((hours_run * blocks) / duration) : blocks;
	if (filled > blocks) filled = blocks;

	string bar_color = "\033[47m";
	if (quadrant == 1) bar_color = "\033[42m";
	else if (quadrant == 2) bar_color = "\033[44m";
	else if (quadrant == 3) bar_color = "\033[41m";
	else bar_color = "\033[47m";

	cout << "[";
	for (int i = 0; i < blocks; i++) {
		if (i < filled) cout << bar_color << " \033[0m";
		else cout << "\033[100m \033[0m";
	}
	int pct = (duration > 0) ? (int)((hours_run * 100) / duration) : 100;
	if (pct > 100) pct = 100;
	cout << "] " << setw(3) << right << pct << "%";
}

void draw_dashboard(Task task[], int taskcount, double hour, int algo_choice, int split_choice) {
	cout << "\033[H\033[J";
	int day = ((hour > 0 ? (int)ceil(hour) - 1 : 0) / 24) + 1;

	cout << "DAY " << day << "/7 | HR " << fixed << setprecision(1) << setw(5) << hour << "/168 | "
		<< (algo_choice == 2 ? "SJF" : "FCFS") << " | "
		<< (split_choice == 1 ? "2h-RR" : "Full") << " | Press [I] to Inject Task\n\n";

	for (int i = 0; i < taskcount; i++) {
		if (task[i].state == -1) continue;

		cout << "Q" << task[i].quadrant << "  ";
		cout << left << setw(16) << task[i].name;
		print_loading_bar(task[i].hours_run, task[i].duration, task[i].quadrant);

		cout << "  " << fixed << setprecision(1) << task[i].hours_run << "/" << task[i].duration << "h  ";

		if (task[i].state == 2) cout << "[RUN]\n";
		else if (task[i].state == 1) cout << "[WAIT]\n";
		else cout << "[DONE]\n";
	}
}

void run_live_scheduler(Task task[], int& taskcount, int algo_choice, int split_choice) {
	sort_tasks(task, taskcount, algo_choice);

	double hour = 0;
	int rr_index = 0;

	while (hour < 168) {
		int active_idx = -1;

		if (split_choice == 2) {
			for (int i = 0; i < taskcount; i++) {
				if (task[i].state == 1 && task[i].hours_run < task[i].duration) {
					active_idx = i;
					break;
				}
			}
		}
		else {
			for (int c = 0; c < taskcount; c++) {
				int idx = (rr_index + c) % taskcount;
				if (task[idx].state == 1 && task[idx].hours_run < task[idx].duration) {
					active_idx = idx;
					rr_index = (idx + 1) % taskcount;
					break;
				}
			}
		}

		if (active_idx == -1) {
			draw_dashboard(task, taskcount, hour, algo_choice, split_choice);
			cout << "\nSchedule Finished at Hour " << fixed << setprecision(1) << hour << "!\n";
			break;
		}

		double rem = task[active_idx].duration - task[active_idx].hours_run;
		double target_slice = (split_choice == 1) ? ((rem >= 2.0) ? 2.0 : rem) : rem;
		double slice_done = 0;
		bool interrupted = false;

		task[active_idx].state = 2;

		while (slice_done < target_slice && hour < 168) {
			double step = ((target_slice - slice_done) >= 1.0) ? 1.0 : (target_slice - slice_done);
			if (hour + step > 168) step = 168 - hour;

			hour += step;
			task[active_idx].hours_run += step;
			slice_done += step;

			if (task[active_idx].hours_run >= task[active_idx].duration - 0.001) {
				task[active_idx].hours_run = task[active_idx].duration;
				task[active_idx].state = 0;
				task[active_idx].completed = (hour <= task[active_idx].deadline);
			}

			draw_dashboard(task, taskcount, hour, algo_choice, split_choice);

			if (_kbhit()) {
				char key = _getch();
				if (key == 'i' || key == 'I') {
					cout << "\n[!] INJECT NEW TASK\n";
					if (task[active_idx].state == 2) task[active_idx].state = 1;
					addtask(task, taskcount, true);
					filter_impossible_tasks(task, taskcount);
					sort_tasks(task, taskcount, algo_choice);
					rr_index = 0;
					interrupted = true;
					break;
				}
			}

			Sleep(350);
		}

		if (!interrupted && task[active_idx].state == 2) {
			task[active_idx].state = 1;
		}
	}
}

int main() {
	enable_ansi_colors();
	cout << "SMART TASK SCHEDULER\n";

	string username;
	loginUser(username);

	char choice;
	do {
		cout << "\n[1] Schedule Tasks   [H] History   [2] Exit: ";
		cin >> choice;

		switch (choice) {
		case '1': {
			Task task[50];
			int taskcount = 0;

			addtask(task, taskcount, false);
			if (taskcount > 0) {
				filter_impossible_tasks(task, taskcount);

				int algo_choice, split_choice;
				cout << "\nAlgorithm (1 = FCFS, 2 = Smallest Job First): ";
				cin >> algo_choice;
				cout << "Split into 2h chunks? (1 = Yes [Round Robin], 2 = No): ";
				cin >> split_choice;

				run_live_scheduler(task, taskcount, algo_choice, split_choice);
				savefile(task, taskcount, username);
			}
			break;
		}
		case 'h':
		case 'H':
			viewhistory(username);
			break;
		case '2':
			break;
		default:
			cout << "Invalid choice.\n";
		}
	} while (choice != '2');

	return 0;
}

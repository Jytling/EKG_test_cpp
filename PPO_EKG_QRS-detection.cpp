/***********************************
* Non est terminus ad perfectionem *
 ***********************************/
#include <bits/stdc++.h>
#include <charconv>
using namespace std;

constexpr int range = 650000;

string filename_samples = "samples_121.csv";
string filename_annotations = "annotations_121m.txt";
constexpr int tol = 55;

//vector<float> reader_samples();
void reader_samples(const string& filename,float array[],int range);
void draw_chart(const float samples[], const vector<float>& comb, const vector<float>& mean, const vector<float>& square);
vector<int> detect_peaks(const vector<float>& array_temp);
vector<int> read_annotations(const string& filename, const size_t& size_array_temp);
void compare_peaks(const vector<int>& peaks, const vector<int>& annotation_peaks, int tolerance);

class Filter_algorithm_1{
    public:
    vector<float> comb_filter(const float array[], int range){
        vector<float> array_comb_filter;
        int N = 7;
        for (int i = N; i < range; i++) {
            array_comb_filter.push_back((array[i]-array[i-N])/10);
        }
        return array_comb_filter;
    }
    vector<float> mean_filter(const vector<float>& array_temp) {
        vector<float> array_mean_filter(array_temp.size());
        const int N = 8;

        float sum = 0.0;

        for (int i = 0; i < array_temp.size(); ++i) {

            sum += array_temp[i];
            if (i >= N) sum -= array_temp[i - N];
            if (i < N - 1) {
                array_mean_filter[i] = array_temp[i];
            }
            else {
                array_mean_filter[i] = sum / N;
            }
        }
        return array_mean_filter;
    }
    vector<float> square_filter(const vector<float>& array_temp) {
        vector<float> array_square_filter(array_temp.size());
        for (int i = 0; i < array_temp.size(); ++i) {
            array_square_filter[i] = array_temp[i] * array_temp[i];
        }
        return array_square_filter;
    }
};

int main() {
    auto tStart = chrono::high_resolution_clock::now();
    static float array[range];
    reader_samples(filename_samples,array, range);
    //vector<float> array = reader_samples();
    Filter_algorithm_1 filter;
    vector<float>array_comb_filter = filter.comb_filter(array, range);
    vector<float>array_mean_filter = filter.mean_filter(array_comb_filter);
    vector<float>array_square_filter = filter.square_filter(array_mean_filter);
    vector<int>detected_peaks = detect_peaks(array_square_filter);
    vector<int>readed_ann = read_annotations(filename_annotations, array_square_filter.size());
    compare_peaks(detected_peaks,readed_ann,tol);

    //draw_chart(array, array_comb_filter, array_mean_filter, array_square_filter);
    auto tEnd = chrono::high_resolution_clock::now();
    auto duration = chrono::duration_cast<chrono::milliseconds>(tEnd - tStart).count();
    cout << duration << " ms";

    return 0;
}

void reader_samples(const string& filename,float array[],int range) {
    string temporary_samples;
    ifstream reader_samples(filename);
    getline(reader_samples, temporary_samples);
    getline(reader_samples, temporary_samples);
    /*for (int i = 0; i < range && reader_samples.good(); ++i) {
        getline(reader_samples, temporary_samples,',');
        getline(reader_samples, temporary_samples);
        array[i] = 2000 * stof(temporary_samples);
    }*/ // ~280ms
    for (int i = 0; i < range && getline(reader_samples, temporary_samples); ++i) {
        const char* text = temporary_samples.data();
        const auto comma = temporary_samples.find(',');

        float sample = 0;
        from_chars(text + comma + 1, text + temporary_samples.size(), sample);
        array[i] = 2000 * sample;
    } // ~130ms
    reader_samples.close();
}

/*vector<float> reader_samples() {
    vector<float> array;
    string temporary_samples;
    ifstream reader_samples("samples_124.csv");
    getline(reader_samples, temporary_samples);
    getline(reader_samples, temporary_samples);
    while (getline(reader_samples, temporary_samples)) {
        const auto comma = temporary_samples.find(',');
        array.push_back(stof(temporary_samples.substr(comma+1)));
    }
    return array;
}*/ //~330ms

void draw_chart(const float samples[], const vector<float>& comb, const vector<float>& mean, const vector<float>& square) {
    constexpr int width = 80;
    constexpr int delay = 7; // That is for samples array which have 7 first elements of our .csv file

    const size_t count = comb.size();
    const float* signals[] = {samples + delay, comb.data(), mean.data(), square.data()};
    const char symbols[] = {'*', '$', '#', '&'};

    float mins[4];
    float maxs[4];

    for (int signal = 0; signal < 4; ++signal) {
        const auto bounds = minmax_element(signals[signal], signals[signal] + count);
        mins[signal] = *bounds.first;
        maxs[signal] = *bounds.second;
    }
    /*
       * Original
       $ Comb
       # Mean
       & Squared  + Overlap
    */

    for (size_t sample = 0; sample < count; ++sample) {
        string row(width, ' ');

        for (int signal = 0; signal < 4; ++signal) {
            const float span = maxs[signal] - mins[signal];
            int column = width / 2;

            if (span > 0) {
                const float position = (signals[signal][sample] - mins[signal]) / span;
                column = static_cast<int>(round(position * (width - 1)));
            }

            row[column] =row[column] == ' ' ? symbols[signal] : '+';
        }

        cout << row << '\n';
    }
}

vector<int> detect_peaks(const vector<float>& array_temp) {
    constexpr size_t search_window = 94;  // 260 ms at 360 Hz
    constexpr size_t wait_samples = 72;   // 200 ms at 360 Hz
    constexpr size_t calibration_samples = 1080;
    constexpr int sample_offset = 14;
    constexpr double threshold_decay = 0.9816;

    vector<int> peaks;
    if (array_temp.empty()) {
        return peaks;
    }

    const size_t calibration_end = min(array_temp.size(), calibration_samples);
    double threshold = *max_element(array_temp.begin(),
                                    array_temp.begin() + calibration_end);
    double peak_sum = 0.0;

    size_t i = 0;
    while (i < array_temp.size()) {
        if (array_temp[i] <= threshold) {
            threshold *= threshold_decay;
            ++i;
            continue;
        }

        const size_t window_end = min(i + search_window, array_temp.size());
        size_t peak_index = i;

        for (size_t j = i + 1; j < window_end; ++j) {
            if (array_temp[j] > array_temp[peak_index]) {
                peak_index = j;
            }
        }

        peaks.push_back(static_cast<int>(peak_index) + sample_offset);

        peak_sum += array_temp[peak_index];
        threshold = peak_sum / peaks.size();

        i = max(window_end, peak_index + wait_samples);
    }

    return peaks;
}

vector<int> read_annotations(const string& filename, const size_t& size_array_temp) {
    constexpr int first_sample = 14;
    const int end_sample = first_sample + static_cast<int>(size_array_temp);
    const string beat_symbols = "NLRAaJSVFejnE/fQ?p";
    vector<int> annotations;
    string temporary_annotations;
    ifstream reader_annotations(filename);
    while (getline(reader_annotations, temporary_annotations)) {
        const auto comma = temporary_annotations.find(',');
        if (comma == string::npos) {
            continue;
        }

        const auto symbol = temporary_annotations.find_first_not_of(" \t", comma + 1);
        if (symbol == string::npos || beat_symbols.find(temporary_annotations[symbol]) == string::npos) {
            continue;
        }

        const int sample = stoi(temporary_annotations.substr(0, comma));
        if (sample >= first_sample && sample <= end_sample) {
            annotations.push_back(sample);
        }
    }
    return annotations;
}

void compare_peaks(const vector<int>& peaks, const vector<int>& annotation_peaks, int tolerance) {
    size_t peak_index = 0;
    size_t annotation_index = 0;
    size_t tp = 0;

    while (peak_index < peaks.size() && annotation_index < annotation_peaks.size()) {
        const int difference = peaks[peak_index] - annotation_peaks[annotation_index];

        if (difference < -tolerance) {
            ++peak_index;
        }
        else if (difference > tolerance) {
            ++annotation_index;
        }
        else {
            ++tp;
            ++peak_index;
            ++annotation_index;
        }
    }

    const size_t fp = peaks.size() - tp;
    const size_t fn = annotation_peaks.size() - tp;

    cout << "TP: " << tp << '\n';
    cout << "FP: " << fp << '\n';
    cout << "FN: " << fn << '\n';
}
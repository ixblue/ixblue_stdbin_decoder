#include <fstream>
#include <iomanip>
#include <iostream>
#include <vector>

#include <ixblue_stdbin_decoder/stdbin_decoder.h>

void printNavData(const ixblue_stdbin_decoder::Data::BinaryNav& nav, int frameCount)
{
    std::cout << "\n========== Frame #" << frameCount << " ==========\n";
    
    // Print timestamp
    if(nav.systemDate.is_initialized())
    {
        std::cout << "System Date: " << nav.systemDate->day << "/"
                  << static_cast<int>(nav.systemDate->month) << "/"
                  << nav.systemDate->year << "\n";
    }
    
    // Print position
    if(nav.position.is_initialized())
    {
        std::cout << "Position:\n"
                  << std::fixed << std::setprecision(9)
                  << "  Latitude:  " << nav.position->latitude_deg << " deg\n"
                  << "  Longitude: " << nav.position->longitude_deg << " deg\n"
                  << std::setprecision(3)
                  << "  Altitude:  " << nav.position->altitude_m << " m\n";
    }
    
    // Print attitude
    if(nav.attitudeHeading.is_initialized())
    {
        std::cout << "Attitude:\n"
                  << std::fixed << std::setprecision(3)
                  << "  Heading: " << nav.attitudeHeading->heading_deg << " deg\n"
                  << "  Roll:    " << nav.attitudeHeading->roll_deg << " deg\n"
                  << "  Pitch:   " << nav.attitudeHeading->pitch_deg << " deg\n";
    }
    
    // Print velocities
    if(nav.speedGeographicFrame.is_initialized())
    {
        std::cout << "Speed (Geographic Frame):\n"
                  << std::fixed << std::setprecision(3)
                  << "  North: " << nav.speedGeographicFrame->north_msec << " m/s\n"
                  << "  East:  " << nav.speedGeographicFrame->east_msec << " m/s\n"
                  << "  Up:    " << nav.speedGeographicFrame->up_msec << " m/s\n";
    }
    
    // Print course and speed over ground
    if(nav.courseSpeedoverGround.is_initialized())
    {
        std::cout << "Course & Speed Over Ground:\n"
                  << std::fixed << std::setprecision(3)
                  << "  Course: " << nav.courseSpeedoverGround->course_over_ground << " deg\n"
                  << "  Speed:  " << nav.courseSpeedoverGround->speed_over_ground << " m/s\n";
    }
    
    // Print accelerations
    if(nav.accelerationVesselFrame.is_initialized())
    {
        std::cout << "Acceleration (Vessel Frame):\n"
                  << std::fixed << std::setprecision(4)
                  << "  X: " << nav.accelerationVesselFrame->xv1_msec2 << " m/s²\n"
                  << "  Y: " << nav.accelerationVesselFrame->xv2_msec2 << " m/s²\n"
                  << "  Z: " << nav.accelerationVesselFrame->xv3_msec2 << " m/s²\n";
    }
    
    // Print rotation rates
    if(nav.rotationRateVesselFrame.is_initialized())
    {
        std::cout << "Rotation Rate (Vessel Frame):\n"
                  << std::fixed << std::setprecision(4)
                  << "  X: " << nav.rotationRateVesselFrame->xv1_degsec << " deg/s\n"
                  << "  Y: " << nav.rotationRateVesselFrame->xv2_degsec << " deg/s\n"
                  << "  Z: " << nav.rotationRateVesselFrame->xv3_degsec << " deg/s\n";
    }
    
    // Print system status
    if(nav.insAlgorithmStatus.is_initialized())
    {
        std::cout << "INS Algorithm Status: 0x" << std::hex << nav.insAlgorithmStatus->status1
                  << std::dec << "\n";
    }
    
    if(nav.insSystemStatus.is_initialized())
    {
        std::cout << "INS System Status: 0x" << std::hex << nav.insSystemStatus->status1
                  << std::dec << "\n";
    }
}

int main(int argc, char** argv)
{
    if(argc < 2)
    {
        std::cerr << "USAGE: file_decoder <binary_file_path>\n";
        std::cerr << "Example: file_decoder 20260521_133957_phins_8113.bin\n";
        return 1;
    }

    const std::string filename = argv[1];
    
    // Open the binary file
    std::ifstream file(filename, std::ios::binary);
    if(!file)
    {
        std::cerr << "Error: Cannot open file '" << filename << "'\n";
        return 1;
    }
    
    std::cout << "Decoding file: " << filename << "\n";
    std::cout << "==========================================\n";
    
    // Get file size
    file.seekg(0, std::ios::end);
    std::streamsize fileSize = file.tellg();
    file.seekg(0, std::ios::beg);
    
    std::cout << "File size: " << fileSize << " bytes\n";
    
    // Read file in chunks to avoid overflowing the decoder's internal circular buffer
    static constexpr std::size_t CHUNK_SIZE = 65536; // 64 KB chunks
    std::vector<uint8_t> chunk(CHUNK_SIZE);

    ixblue_stdbin_decoder::StdBinDecoder decoder;
    int frameCount = 0;
    int errorCount = 0;

    try
    {
        while(file)
        {
            file.read(reinterpret_cast<char*>(chunk.data()), CHUNK_SIZE);
            const std::streamsize bytesRead = file.gcount();
            if(bytesRead <= 0)
                break;

            decoder.addNewData(chunk.data(), static_cast<std::size_t>(bytesRead));

            while(decoder.parseNextFrame())
            {
                frameCount++;
                auto navData = decoder.getLastNavData();
                printNavData(navData, frameCount);
            }
        }
        file.close();

        std::cout << "\n==========================================\n";
        std::cout << "Decoding complete!\n";
        std::cout << "Total frames decoded: " << frameCount << "\n";

        if(errorCount > 0)
        {
            std::cout << "Parsing errors: " << errorCount << "\n";
        }
    }
    catch(const std::exception& e)
    {
        std::cerr << "\nParser error: " << e.what() << '\n';
        std::cerr << "Frames successfully decoded before error: " << frameCount << "\n";
        return 1;
    }
    
    return 0;
}

#include <zcio/zcio.h>
#include <iostreams/archive_stream.hpp>
using namespace iostreams;

archive_stream::archive_stream(const std::string& archivePath, std::ios::openmode mode):
    std::iostream(nullptr),
    archive(nullptr),
    mode(mode),
    archivePath(archivePath),
    entryOpen(false),
    pos(0)
{
    if (mode & std::ios::in)
    {
        init_reader();
    }
    if (mode & std::ios::out)
    {
        init_writer();
    }

    this->rdbuf(&buffer);
}

archive_stream::~archive_stream()
{
    try
    {
        if ((mode & std::ios::out) && entryOpen)
        {
            flush_write();
        }
    }
    catch (...)
    {
    }

    if (archive)
    {
        zcio_archive_close(archive);
        archive = nullptr;
    }
}

std::vector<std::string> archive_stream::list_entries()
{
    if (!(mode & std::ios::in))
    {
        throw std::runtime_error("list_entries is only available in read mode");
    }

    size_t count = 0;
    char** entries = zcio_archive_entries(archive, &count);
    if (!entries && count > 0)
    {
        throw std::runtime_error(zcio_last_error());
    }

    std::vector<std::string> result;
    result.reserve(count);
    for (size_t i = 0; i < count; ++i)
    {
        result.emplace_back(entries[i]);
    }
    if (entries)
    {
        zcio_strv_free(entries, count);
    }
    return result;
}

void archive_stream::set_entry(const std::string& name)
{
    if ((mode & std::ios::out) && entryOpen)
    {
        flush_write();
    }

    buffer.data.clear();
    buffer.pos = 0;
    buffer.dirty = true;
    entryName = name;

    if (mode & std::ios::in)
    {
        if (zcio_archive_set_entry(archive, name.c_str()) != ZCIO_OK)
        {
            throw std::runtime_error(zcio_last_error());
        }
        char chunk[4096];
        for (;;)
        {
            int64_t n = zcio_archive_read(archive, chunk, sizeof chunk);
            if (n < 0)
            {
                throw std::runtime_error(zcio_last_error());
            }
            if (n == 0)
            {
                break;
            }
            buffer.data.insert(buffer.data.end(), chunk, chunk + n);
        }
        buffer.pos = 0;
        buffer.dirty = true;
        return;
    }

    if (mode & std::ios::out)
    {
        entryOpen = true;
    }
}

std::string archive_stream::get_entry_string()
{
    return std::string(
        (std::istreambuf_iterator<char>(*this)),
        std::istreambuf_iterator<char>()
    );
}

archive_stream::MemoryBuffer::MemoryBuffer()
{
    data.reserve(4096);
}

iostreams::archive_stream::int_type archive_stream::MemoryBuffer::overflow(int_type ch)
{
    if (ch != EOF)
    {
        data.push_back(static_cast<char>(ch));
    }
    return ch;
}

iostreams::archive_stream::int_type archive_stream::MemoryBuffer::underflow()
{
    if (gptr() == nullptr || dirty)
    {
        dirty = false;
        if (data.empty())
        {
            return traits_type::eof();
        }

        setg(data.data(), data.data(), data.data() + data.size());
        return traits_type::to_int_type(*gptr());
    }

    if (gptr() >= egptr())
    {
        return traits_type::eof();
    }

    return traits_type::to_int_type(*gptr());
}

void archive_stream::MemoryBuffer::reset_read()
{
    dirty = true;
}

void archive_stream::init_reader()
{
    archive = zcio_archive_open(archivePath.c_str(), ZCIO_ARCHIVE_READ);
    if (!archive)
    {
        throw std::runtime_error(zcio_last_error());
    }
}

void archive_stream::init_writer()
{
    archive = zcio_archive_open(archivePath.c_str(), ZCIO_ARCHIVE_WRITE);
    if (!archive)
    {
        throw std::runtime_error(zcio_last_error());
    }
}

void archive_stream::flush_write()
{
    if (!entryOpen)
    {
        return;
    }
    if (zcio_archive_set_entry(archive, entryName.c_str()) != ZCIO_OK)
    {
        throw std::runtime_error(zcio_last_error());
    }
    if (!buffer.data.empty())
    {
        int64_t written = zcio_archive_write(archive, buffer.data.data(), buffer.data.size());
        if (written != static_cast<int64_t>(buffer.data.size()))
        {
            throw std::runtime_error(zcio_last_error());
        }
    }
    entryOpen = false;
}

#include "Scenes.hpp"

void FTasks::Data::writeContainerString(const FTasks::NoteContainer& container, const UFZ::File& file) noexcept
{
    for (size_t i = 0; i < container.size(); i++)
    {
        const auto& a = container[i];
        file.write((void*)a.first.data(), a.first.size());
        file.write((void*)newLine, 1);
        file.write((void*)a.second.data(), a.second.size());

        if (i < (container.size() - 1))
            file.write((void*)newLine, 1);
    }
}

void FTasks::Data::readContainerString(FTasks::NoteContainer& container, const UFZ::File& file) noexcept
{
    std::string content;
    content.resize(file.size());
    content.resize(file.read(content.data(), content.size()));

    container.clear();

    size_t offset = 0;
    auto readLine = [&] {
        if (offset >= content.size())
            return std::string{};

        const size_t newline = content.find('\n', offset);
        auto line = content.substr(offset, newline - offset);
        offset = newline == std::string::npos ? content.size() : newline + 1;

        // Older versions wrote the zero padding from the text input buffer.
        const size_t padding = line.find('\0');
        if (padding != std::string::npos)
            line.resize(padding);
        return line;
    };

    while (offset < content.size())
    {
        auto title = readLine();
        auto description = readLine();
        container.emplace_back(std::move(title), std::move(description));
    }
}

void FTasks::Data::save(const UFZ::Application& application) noexcept
{
    UFZ::File file{};

    const auto* ctx = CTX(application.getUserPointer());
    if (file.open(application.getFilesystem(), TASKS_TODO_DATA_FILE, FSAM_WRITE, FSOM_CREATE_ALWAYS))
        writeContainerString(ctx->containers.todo, file);
    file.close();
    if (file.open(application.getFilesystem(), TASKS_DONE_DATA_FILE, FSAM_WRITE, FSOM_CREATE_ALWAYS))
        writeContainerString(ctx->containers.done, file);
}

void FTasks::Data::load(const UFZ::Application& application) noexcept
{
    UFZ::File file{};

    auto* ctx = CTX(application.getUserPointer());
    if (file.open(application.getFilesystem(), TASKS_TODO_DATA_FILE, FSAM_READ_WRITE, FSOM_OPEN_EXISTING))
    {
        if (file.size() == 0)
            return;
        readContainerString(ctx->containers.todo, file);
    }
    file.close();
    if (file.open(application.getFilesystem(), TASKS_DONE_DATA_FILE, FSAM_READ_WRITE, FSOM_OPEN_EXISTING))
    {
        if (file.size() == 0)
            return;
        readContainerString(ctx->containers.done, file);
    }
}